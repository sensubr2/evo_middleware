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
*  Task/Module Name            : Query Manager / Query Controller
*  File Name                   : mhsi_qc_query_mgr.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 06/05/2010
*
*  Description                 : This source file implements the functionality
*                                interact with DBEngine & manage SQL Query
*                                operations.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"

/*******************************************************************************
 *  Function Name : MHSI_QC_PrepStringStmt
 ******************************************************************************/
 /*!
 *  @brief          Function to prepare SQL queries related to string db.
 *
 *  @param[in]      slot - pointer to the String database.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_PrepStringStmt(
                                MHSI_QC_DB_SLOT* slot,
                                const MHSI_QC_QUERY* query)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PrepStringStmt");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_GET_STRING_PREPARED)) == (uint32_t)false)
        {

            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_STRING_QUERY_GET_STRING].query_string,
                            -1,
                            &(slot->prep_stmt.str_prep_stmt.prep_stmt_get_string),
                            NULL);

            if (DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_STRING_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                                 "MHSI_QC_STRING_QUERY_GET_STRING failed."
                                 "status: %d\n error message: %s\n",
                                 db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        slot->prep_state,
                        QUERY_GET_STRING_HANDLE_PREPARED)) == (uint32_t)false)
        {

            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_STRING_QUERY_GET_STRING_HANDLE].query_string,
                            -1,
                            &(slot->prep_stmt.str_prep_stmt.prep_stmt_get_string_handle),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_STRING_HANDLE_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                                 "MHSI_QC_STRING_QUERY_GET_STRING_HANDLE "
                             "failed. status: %d\n error message: %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FinaliseStringStmt
 ******************************************************************************/
 /*!
 *  @brief          Function to finalise the prepared statement that are done
 *                  on String database
 *
 *  @param[in]      slot - pointer to the string db slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_FinaliseStringStmt(
                                            MHSI_QC_DB_SLOT* slot)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FinaliseStringStmt");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(NULL == slot)
        {
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                            slot->prep_state,
                            QUERY_GET_STRING_PREPARED)) ==
                                    (uint32_t)QUERY_GET_STRING_PREPARED)
        {
            db_status = DBENGINE_API_Finalize(
                            slot->prep_stmt.str_prep_stmt.prep_stmt_get_string);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_get_string "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_STRING_PREPARED);


        }

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                            slot->prep_state,
                            QUERY_GET_STRING_HANDLE_PREPARED)) ==
                                (uint32_t)QUERY_GET_STRING_HANDLE_PREPARED)
        {
            status = DBENGINE_API_Finalize(
                        slot->prep_stmt.str_prep_stmt.prep_stmt_get_string_handle);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(
                                ("Finalisation of prep_stmt_get_string_handle "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_STRING_HANDLE_PREPARED);
        }

        if((MHSI_QC_GET_DB_ELEMENT_STATE(slot->prep_state,
                                        MHSI_QC_DB_OPEN)) ==
                                            MHSI_QC_DB_OPEN)
        {
            status = MHSI_QC_CloseDB(slot->db_handle);

            if(MHSI_INT_STATUS_OK == status)
            {
                MHSI_QC_RESET_DB_ELEMENT_STATE(slot->prep_state,
                                               MHSI_QC_DB_OPEN);
            }

            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_CloseDB failed. status: %d",
                                    status));
            }

        }

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_PrepEventStmt
 ******************************************************************************/
 /*!
 *  @brief          Function to prepare SQL queries related to event db.
 *
 *  @param[in]      slot - pointer to the Event database.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_PrepEventStmt(
                                MHSI_QC_DB_SLOT* slot,
                                const MHSI_QC_QUERY* query)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PrepEventStmt");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {

        /** Prepare MHSI_QC_EVENT_QUERY_TYPE_BY_DATE_TIME statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_BY_DATE_TIME_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_EVENT_QUERY_TYPE_BY_DATE_TIME].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_by_date_time),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_DATE_TIME_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "MHSI_QC_EVENT_QUERY_TYPE_BY_DATE_TIME failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

#ifdef ENABLE_IBSI_SUPPORT
        /** Prepare MHSI_QC_EVENT_QUERY_TYPE_BY_GROUP_ID statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_BY_GROUP_ID_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_EVENT_QUERY_TYPE_BY_GROUP_ID].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_by_group_id),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_GROUP_ID_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "MHSI_QC_EVENT_QUERY_TYPE_BY_GROUP_ID failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

        }


		/** Prepare QUERY_BY_GROUP_INFO_PREPARED statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_BY_GROUP_INFO_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_QUERY_TYPE_GET_GRP_INFO].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_by_group_info),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_GROUP_INFO_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "QUERY_BY_GROUP_INFO_PREPARED failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

        }
#endif

        /** Prepare MHSI_QC_EVENT_QUERY_TYPE_BY_EVENT_ID statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_BY_EVENT_ID_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_EVENT_QUERY_TYPE_BY_EVENT_ID].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_EVENT_ID_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "MHSI_QC_EVENT_QUERY_TYPE_BY_EVENT_ID failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        /** Prepare MHSI_QC_EVENT_QUERY_TYPE_CONTENT_FRAG statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_GET_CONTENT_FRAGMENT_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_EVENT_QUERY_TYPE_CONTENT_FRAG].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_content_frag),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_CONTENT_FRAGMENT_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "MHSI_QC_EVENT_QUERY_TYPE_CONTENT_FRAG failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        /** Prepare MHSI_QC_EVENT_QUERY_TYPE_WINDOW_EVENTS statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_GET_WINDOW_EVENTS_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_EVENT_QUERY_TYPE_WINDOW_EVENTS].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_get_win_events),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_WINDOW_EVENTS_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "MHSI_QC_EVENT_QUERY_TYPE_WINDOW_EVENTS failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

#ifndef ENABLE_IBSI_SUPPORT
        /** Prepare MHSI_QC_EVENT_QUERY_TYPE_USING_C_HANDLE statement */
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_GET_INFO_USING_C_HANDLE_PREPARED)) == (uint32_t)false)
        {
            db_status = DBENGINE_API_Prepare(
                            slot->db_handle,
                            query[MHSI_QC_EVENT_QUERY_TYPE_USING_C_HANDLE].query_string,
                            -1,
                            &(slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle),
                            NULL);

            if(DBENGINE_API_STATUS_OK == db_status)
            {
                MHSI_QC_SET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_INFO_USING_C_HANDLE_PREPARED);
            }

            else
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                             "MHSI_QC_EVENT_QUERY_TYPE_USING_C_HANDLE failed."
                             "status = %d\n error message = %s\n",
                             db_status, MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
#endif
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_FinaliseEventStmt
 ******************************************************************************/
 /*!
 *  @brief          Function to finalise the prepared statement that are done
 *                  on Event database
 *
 *  @param[in]      slot - pointer to the event db slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_FinaliseEventStmt(MHSI_QC_DB_SLOT* slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FinaliseEventStmt");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
            if(NULL == slot)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_DATE_TIME_PREPARED)) ==
                                                 QUERY_BY_DATE_TIME_PREPARED)
            {
                db_status = DBENGINE_API_Finalize(
                                        slot->prep_stmt.evt_prep_stmt.prep_stmt_by_date_time);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_by_date_time "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        QUERY_BY_DATE_TIME_PREPARED);
            }

#ifdef ENABLE_IBSI_SUPPORT
            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_GROUP_ID_PREPARED)) ==
                                                 QUERY_BY_GROUP_ID_PREPARED)
            {

                db_status = DBENGINE_API_Finalize(
                                        slot->prep_stmt.evt_prep_stmt.prep_stmt_by_group_id);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_by_group_id "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        QUERY_BY_GROUP_ID_PREPARED);
            }

		if((MHSI_QC_GET_DB_ELEMENT_STATE(
								slot->prep_state,
								QUERY_BY_GROUP_INFO_PREPARED)) ==
											 QUERY_BY_GROUP_INFO_PREPARED)
		{

			db_status = DBENGINE_API_Finalize(
									slot->prep_stmt.evt_prep_stmt.prep_stmt_by_group_info);

			if(DBENGINE_API_STATUS_OK != db_status)
			{
				MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_by_group_info "
							 "failed. status:%d\n error:%s\n", db_status,
							 MHSI_QC_DBErrorMsg(slot->db_handle)));
				status = MHSI_INT_STATUS_NOT_OK;
				break;
			}

			MHSI_QC_RESET_DB_ELEMENT_STATE(
									slot->prep_state,
									QUERY_BY_GROUP_INFO_PREPARED);
		}

			
#endif

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_BY_EVENT_ID_PREPARED)) ==
                                                QUERY_BY_EVENT_ID_PREPARED)
            {
                db_status = DBENGINE_API_Finalize(
                                        slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_by_event_id "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        QUERY_BY_EVENT_ID_PREPARED);
            }

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_CONTENT_FRAGMENT_PREPARED)) ==
                                                QUERY_GET_CONTENT_FRAGMENT_PREPARED)
            {
                db_status = DBENGINE_API_Finalize(
                                        slot->prep_stmt.evt_prep_stmt.prep_stmt_content_frag);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_content_frag "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        QUERY_GET_CONTENT_FRAGMENT_PREPARED);


            }

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_WINDOW_EVENTS_PREPARED)) ==
                                                QUERY_GET_WINDOW_EVENTS_PREPARED)
            {
                db_status = DBENGINE_API_Finalize(
                                        slot->prep_stmt.evt_prep_stmt.prep_stmt_get_win_events);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_content_frag "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        QUERY_GET_WINDOW_EVENTS_PREPARED);


            }

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_INFO_USING_C_HANDLE_PREPARED)) ==
                                            QUERY_GET_INFO_USING_C_HANDLE_PREPARED)
            {
                db_status = DBENGINE_API_Finalize(
                                        slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_FATAL(("Finalisation of prep_stmt_content_frag "
                                 "failed. status:%d\n error:%s\n", db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        QUERY_GET_INFO_USING_C_HANDLE_PREPARED);


            }

            (void) MHSI_QC_FinaliseEventStmtEx(slot);

            if((MHSI_QC_GET_DB_ELEMENT_STATE(slot->prep_state,
                                               MHSI_QC_DB_OPEN)) == MHSI_QC_DB_OPEN)
            {
                status = MHSI_QC_CloseDB(slot->db_handle);

                if(MHSI_INT_STATUS_OK == status)
                {
                    MHSI_QC_RESET_DB_ELEMENT_STATE(slot->prep_state,
                                                   MHSI_QC_DB_OPEN);
                }

                else
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_CloseDB failed. status: %d",
                                                                    status));
                }
            }

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_FinaliseStmt
 ******************************************************************************/
 /*!
 *  @brief          This function is used to finalise the prepared statements
 *                  on respective database.
 *
 *  @param[in]      db_type - type of the database i.e., Event or String.
 *
 *  @param[in]      slot - pointer to database slot, i.e., Event or String
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_FinaliseStmt(
                        MHSI_INT_FILE_TYPE db_type,
                        MHSI_QC_DB_SLOT* slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FinaliseStmt");
    MHSI_QC_LOG_FN_ENTRY();

    switch(db_type)
    {
        case MHSI_INT_FILE_TYPE_EVENT:
        {
            status = MHSI_QC_FinaliseEventStmt(slot);
        }
        break;

        case MHSI_INT_FILE_TYPE_STRING:
        case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
        {
            status = MHSI_QC_FinaliseStringStmt(slot);
        }
        break;

        case MHSI_INT_FILE_TYPE_SERVICE:
        {
            status = MHSI_INT_STATUS_OK;
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Invalid db_type value."));
        }
        break;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_OpenDB
 ******************************************************************************/
 /*!
 *  @brief          This function is used to open the given database.
 *
 *  @param[out]     db_handle - output of the database handle.
 *
 *  @param[in]      filename - database name.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_OpenDB(
                        DBENGINE_API_DbContext** db_handle,
                        const char* file_name)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag= false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_OpenDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(NULL == file_name)
        {
            MHSI_QC_LOG_ERROR(("file_name is Null."));
            break;
        }

        db_status = DBENGINE_API_Open(
                        file_name,
                        db_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Open Failed fn %s sta 0x%X err_msg: %s",
                                file_name, db_status, MHSI_QC_DBErrorMsg(*db_handle)));
#ifdef TEST_CODE
            BFS_PrintAllBFSFilesInfo();
#endif
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }


            /* SET PRAGMA JOURNAL */
        db_status = DBENGINE_API_Exec(
                        *db_handle,
                        (char*)"PRAGMA journal_mode=OFF;",
                         NULL,
                         NULL,
                         NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec to set PRAGMA journal_mode failed."
                              " status: %d\n err_msg: %s", db_status,
                              MHSI_QC_DBErrorMsg(*db_handle)));
#ifdef TEST_CODE
            Dump_all_files_details();
            {
                BFS_STATUS status;
                BFS_API_GetLastError(&status);
                MHSI_QC_LOG_FATAL("Last error is %u", status);
            }
            BFS_PrintAllBFSFilesInfo();
#endif
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /* SET PRAGMA CACHE_SIZE */
        db_status = DBENGINE_API_Exec(
                        *db_handle,
                        (char*)"PRAGMA cache_size=-1;",
                        NULL,
                        NULL,
                        NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
#ifdef TEST_CODE
            BFS_PrintAllBFSFilesInfo();
#endif
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec to set PRAGMA cache_size failed."
                              " status: %d\n err_msg: %s", db_status,
                              MHSI_QC_DBErrorMsg(*db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

    }while(flag);

    if(MHSI_INT_STATUS_OK != status)
    {
        /* Close the DB in case of any error.
           Close is needed even if DBENGINE_API_Open failed in order to 
           release the resources (refer sqlite/DBEngine documentation) */
        (void)DBENGINE_API_Close(*db_handle);
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_CloseDB
 ******************************************************************************/
 /*!
 *  @brief          Function to close the database.
 *
 *  @param[in]      db_handle - handle of the opened database.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_CloseDB(
                                DBENGINE_API_DbContext* db_handle)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_CloseDB");
    MHSI_QC_LOG_FN_ENTRY();

    db_status = DBENGINE_API_Close(db_handle);

    if (DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_FATAL(("DBENGINE_API_Close failed. status: %d\n"
                        "err_msg: %s", db_status, MHSI_QC_DBErrorMsg(db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

