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
*  Task/Module Name            : Group Database Manager / Query Controller
*  File Name                   : mhsi_qc_group_db_ibsi.c
*  Author                      : Veerakumar Sudhakar
*  Originated                  : 21/10/2016
*
*  Description                 : This source file implements the functionality
*                                required to operate on Group database.
*
******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_common.h"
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


/*! @brief  values to check whether statement prepared or not */
#define QUERY_GET_GRP_INFO_FOR_ID_PREPARED (0x00000001U)

/*! @brief  value to check group db mutex initialised or not */
#define MHSI_QC_GRP_DB_MUTEX_INITIALISED   (0x00000002U)
/*! @brief  value to check db open or not */
#define MHSI_QC_GRP_DB_OPEN                (0x80000000U)


typedef struct MHSI_QC_GRP_DB_MGMT_TAG
{
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];
    DBENGINE_API_DbContext *dbHandle;
    SYSTEMUTIL_THR_Mutex_t  db_mutex;
    MHSI_QC_SEGMENT_STATE segment_state;
    uint32_t db_state;
    /* Prepared Statements */
    DBENGINE_API_Stmt *stmt_get_grp_info_for_grp_id;
    uint8_t user_count;
    bool awaiting_release;
}MHSI_QC_GRP_DB_MGMT;

static MHSI_QC_GRP_DB_MGMT f_mhsi_qc_grp_db = {{NULL_TERMINATOR},NULL, SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE, MHSI_QC_SEG_STATE_IDLE, 0U, 0,(uint8_t)0,(bool)false};

static char f_mhsi_qc_query_get_grp_info_for_grp_id[] = "SELECT parent_group_id, poster_url FROM 'Group' WHERE group_id =:A";

static bool f_mhsi_qc_grp_db_initialised = (bool)false;

extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

typedef enum MHSI_QC_QUERY_TYPE_GRP_DB_TAG
{
    MHSI_QC_QUERY_TYPE_UNDEF,
    MHSI_QC_QUERY_TYPE_GET_GROUP_INFO,
    MHSI_QC_QUERY_TYPE_LASTVALUE
}MHSI_QC_QUERY_TYPE_GRP_DB;

static MHSI_QC_QUERY f_mhsi_qc_query_grp_db[] = {
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_UNDEF,
        NULL
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_GROUP_INFO,
        f_mhsi_qc_query_get_grp_info_for_grp_id
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_LASTVALUE,
        NULL
    }
};

MHSI_INT_STATUS MHSI_QC_GetIBSIGrpInfoByGrpId(            uint16_t group_id, 
	                                                      MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO *group_info);

/******************************************************************************
 *  Function Name : MHSI_QC_GetSeriesIDListForGivenShow
 *****************************************************************************/
 /*!
 *  @brief          This function fetches series_id list for the given Show ID
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetSeriesIDListForGivenShow(
                                        uint32_t show_id,
                                        uint32_t *series_list,
                                        uint32_t *num_series)
/******************************************************************************/
{
    return MHSI_INT_STATUS_NOT_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEHandleForGivenGIDUPID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches e_handle for the given GID, GID & UPID,
 *                  GID, UPID & TimeWindow, GID & TimeWindow combination.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEHandleForGivenGIDUPID(
                                        MHSI_QC_EX_GROUP_REQUEST *group_request,
                                        MHSI_QC_COMPLETE_EVENT_REQUEST *res_e_handle,
                                        uint8_t *num_of_results)
/******************************************************************************/
{
    return MHSI_INT_STATUS_NOT_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetGroupExpirationTime
 *****************************************************************************/
 /*!
 *  @brief          This function gets the group expiration time from the
 *                  group db given group id. Also, the program expiry is
 *                  got by decoding the group binxml fragment.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetExpirationTime(
                                        uint32_t group_id,
                                        uint32_t* group_expiration_time)
/******************************************************************************/
{
    return MHSI_INT_STATUS_NOT_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetGrpInfoByGrpId
 *****************************************************************************/
 /*!
 *  @brief          This function gets the group information(season/episode num)


 *                  from the group db given group id.
 *
 *  @param[in]      group_id - group ID of group from which group information
 *                             is to be retrieved.
 *  @param[out]     grp_info - group information retrieved.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetGrpInfoByGrpId(uint32_t program_id,
                                          uint32_t group_id,
                                          MHSI_QC_GRP_SCHEMA_FIELD grp_sch_field,
                                          MHSI_QC_GROUP_OUTPUT_INFO *grp_info)
/******************************************************************************/
{
    return MHSI_INT_STATUS_NOT_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_FinaliseGroupDB
 *****************************************************************************/
 /*!
 *  @brief          This function finalises the statements prepared on
 *                  the group db and resets the relevant states prior to
 *                  to the release of the file for updation.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_FinaliseGroupDB(void)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FinaliseGroupDB");
    MHSI_QC_LOG_FN_ENTRY();


    if(NULL == f_mhsi_qc_grp_db.dbHandle)
    {
        status = MHSI_INT_STATUS_OK;
    }
    else
    {
        do
        {
           status = MHSI_QC_ChangeSegState(
                            &(f_mhsi_qc_grp_db.segment_state),
                            MHSI_QC_SEG_STATE_RELEASE,
                            &(f_mhsi_qc_grp_db.user_count),
                            &(f_mhsi_qc_grp_db.awaiting_release));

           if(MHSI_INT_STATUS_OK == status)
           {
                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                    f_mhsi_qc_grp_db.db_state,
                    QUERY_GET_GRP_INFO_FOR_ID_PREPARED)) == QUERY_GET_GRP_INFO_FOR_ID_PREPARED)
                {
                    db_status = DBENGINE_API_Finalize(
                                            f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id);


                    if(DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize:"
                                         "f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time:"
                                         "status:%d error:%s\n",db_status,
                                         MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    MHSI_QC_RESET_DB_ELEMENT_STATE(
                                            f_mhsi_qc_grp_db.db_state,
                                            QUERY_GET_GRP_INFO_FOR_ID_PREPARED);
                }

                if((MHSI_QC_GET_DB_ELEMENT_STATE(f_mhsi_qc_grp_db.db_state,
                                 MHSI_QC_GRP_DB_OPEN)) == MHSI_QC_GRP_DB_OPEN)
                {
                    db_status = DBENGINE_API_Close(f_mhsi_qc_grp_db.dbHandle);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Close:"
                                         "status:%d error:%s\n",db_status,
                                         MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    MHSI_QC_RESET_DB_ELEMENT_STATE(f_mhsi_qc_grp_db.db_state,
                                                   MHSI_QC_GRP_DB_OPEN);
                }

                if((MHSI_QC_GET_DB_ELEMENT_STATE(f_mhsi_qc_grp_db.db_state,
                                                 MHSI_QC_GRP_DB_MUTEX_INITIALISED))
                                                    == MHSI_QC_GRP_DB_MUTEX_INITIALISED)
                {
                    (void)SYSTEMUTIL_THR_MutexDestroy(
                                                  &(f_mhsi_qc_grp_db.db_mutex));

                    MHSI_QC_RESET_DB_ELEMENT_STATE(
                                                f_mhsi_qc_grp_db.db_state,
                                                MHSI_QC_GRP_DB_MUTEX_INITIALISED);
                }
           }
           else if(MHSI_INT_STATUS_ASYNC == status)
           {
               MHSI_QC_LOG_WARN(("%s shall be released asynchronously.",
                               f_mhsi_qc_grp_db.file_name));
           }
           else
           {
               MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState FAILED"));
           }
        }while(flag);

        if(MHSI_INT_STATUS_OK == status)
        {
            if(MHSI_INT_STATUS_OK == MHSI_QC_LockChkVarMutex())
            {
                f_mhsi_qc_grp_db_initialised = (bool)false;

                if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }

            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }

            (void)MHSI_CC_IFToQC_ReleaseFile(f_mhsi_qc_grp_db.file_name);

            MHSI_QC_LOG_INFO2(("%s released.", f_mhsi_qc_grp_db.file_name));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_InitialiseGrpDB
 ******************************************************************************/
 /*!
 *  @brief          This function is called once the QC is apprised of the
 *                  successful acquisition of group db. It prepares the
 *                  necessary queries and sets corresponding flags.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_InitialiseGrpDB(void)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CC_GET_FILE get_file_info;
    MHSI_CC_FILE_INFO file_information;
    bool state_set = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitialiseGrpDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        get_file_info.file_type = MHSI_INT_FILE_TYPE_GROUP;
        get_file_info.request_type = MHSI_INT_FILE_INFO_BASED_ON_INDEX;
        get_file_info.file_details.file_index = 1U;

        memset(
        &f_mhsi_qc_grp_db,
        0,
        sizeof(f_mhsi_qc_grp_db));

        f_mhsi_qc_grp_db.segment_state = MHSI_QC_SEG_STATE_CREATION;


        file_information.decompressed_filename = f_mhsi_qc_grp_db.file_name;
        status = MHSI_CC_IFToQC_GetFile(
                             &get_file_info,
                             &file_information);

        if(MHSI_INT_STATUS_OK != status)
        {
#ifdef ENABLE_MOCK_FULL_STACK_IBSI
            strcpy(file_information.decompressed_filename, "/tmp/ram/mhsi/dcmp/group.db");
#else
            MHSI_QC_LOG_ERROR(("MHSI_CC_IFToQC_GetFile() failed 0x%X", status));
            break;
#endif
        }

        f_mhsi_qc_grp_db.segment_state = MHSI_QC_SEG_STATE_IDLE;

        status = MHSI_QC_ChangeSegState(
                            &(f_mhsi_qc_grp_db.segment_state),
                            MHSI_QC_SEG_STATE_EXEC,
                            &(f_mhsi_qc_grp_db.user_count),
                            &(f_mhsi_qc_grp_db.awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState Failed 0x%X seg %u user %u await %u",
                    status,
                    f_mhsi_qc_grp_db.segment_state,
                    f_mhsi_qc_grp_db.user_count,
                    f_mhsi_qc_grp_db.awaiting_release));

            (void)MHSI_CC_IFToQC_ReleaseFile(file_information.decompressed_filename);
            break;
        }

        state_set = (bool)true;

        status = MHSI_QC_OpenDB(
                &(f_mhsi_qc_grp_db.dbHandle),
                file_information.decompressed_filename);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_OpenDB status:%d"
                            "err_msg: %s" , status,
                            MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));

            (void)MHSI_CC_IFToQC_ReleaseFile(file_information.decompressed_filename);

            break;
        }

        MHSI_QC_SET_DB_ELEMENT_STATE(
                        f_mhsi_qc_grp_db.db_state,
                        MHSI_QC_GRP_DB_OPEN);

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(
                                  &(f_mhsi_qc_grp_db.db_mutex),
                                  NULL,
                                  g_mhsi_qc_resource_mgmt.thread_context))
        {
            MHSI_QC_LOG_FATAL(("SYSTEMUTIL_THR_MutexInit Failed 0x%X thread 0x%X",
                    status,
                    g_mhsi_qc_resource_mgmt.thread_context));

            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_SET_DB_ELEMENT_STATE(
                                f_mhsi_qc_grp_db.db_state,
                                MHSI_QC_GRP_DB_MUTEX_INITIALISED);

        db_status = DBENGINE_API_Prepare(
                 f_mhsi_qc_grp_db.dbHandle,
                 f_mhsi_qc_query_grp_db[MHSI_QC_QUERY_TYPE_GET_GROUP_INFO].query_string,
                 -1,
                 &(f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id),
                 NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare status:"
                         "QUERY_GET_GRP_INFO_FOR_ID_PREPARED :%d\t %s",
                         db_status, MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_SET_DB_ELEMENT_STATE(
                                f_mhsi_qc_grp_db.db_state,
                                QUERY_GET_GRP_INFO_FOR_ID_PREPARED);
        if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        f_mhsi_qc_grp_db_initialised = (bool)true;

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
    }while(flag);

    if(state_set)
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_grp_db.segment_state),
                                    MHSI_QC_SEG_STATE_IDLE,
                                    &(f_mhsi_qc_grp_db.user_count),
                                    &(f_mhsi_qc_grp_db.awaiting_release)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        if((MHSI_QC_SEG_STATE_RELEASE == f_mhsi_qc_grp_db.segment_state) ||
           (MHSI_INT_STATUS_OK != status))
        {
            (void)MHSI_QC_FinaliseGroupDB();
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}
#ifdef ENABLE_MOCK_FULL_STACK_IBSI

/******************************************************************************
 *  Function Name : MHSI_QC_IdleGroupDB
 *****************************************************************************/
 /*!
 *  @brief          This function restores the Group DB state to
 *                  MHSI_QC_SEG_STATE_IDLE. If an update is due, the Group DB
 *                  is finalised.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_IdleGroupDB(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FinaliseGroupDB");
    MHSI_QC_LOG_FN_ENTRY();

    if(MHSI_INT_STATUS_OK != MHSI_QC_ChangeSegState(
                                &(f_mhsi_qc_grp_db.segment_state),
                                MHSI_QC_SEG_STATE_IDLE,
                                &(f_mhsi_qc_grp_db.user_count),
                                &(f_mhsi_qc_grp_db.awaiting_release)))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    if(MHSI_QC_SEG_STATE_RELEASE == f_mhsi_qc_grp_db.segment_state)
    {
        (void)MHSI_QC_FinaliseGroupDB();
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}
/******************************************************************************
 *  Function Name : MHSI_QC_GetIBSIGrpInfoByGrpIdCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_get_grp_info_for_grp_id.
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetIBSIGrpInfoByGrpIdCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO* group_info = result;
    char *          media_entry_fmt = "[{\"url\": \"%s\"}]";

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetIBSIGrpInfoByGrpIdCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT parent_group_id, poster_url
     * FROM 'Group' WHERE group_id =:A;
     */

    str_len = str_len;
    argc    = argc;
    p_arg   = p_arg;

    sprintf(group_info->media_url, media_entry_fmt, str_val[MHSI_QC_RESULT_ELEMENT_1]);

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}

#endif

/******************************************************************************
 *  Function Name : MHSI_QC_GetIBSIGrpInfoByGrpId
 *****************************************************************************/
 /*!
 *  @brief          This function is used to fetch, from the IBSI group db, the group
 *                     info like media, group name and parent groupdb
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition .
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetIBSIGrpInfoByGrpId(uint16_t group_id, MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO *group_info)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

#ifdef ENABLE_MOCK_FULL_STACK_IBSI
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetGrpInfoByGrpId");
    MHSI_QC_LOG_FN_ENTRY();


    do
    {
        if(NULL == group_info)
        {
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        status = MHSI_QC_ChangeSegState(
                            &(f_mhsi_qc_grp_db.segment_state),
                            MHSI_QC_SEG_STATE_EXEC,
                            &(f_mhsi_qc_grp_db.user_count),
                            &(f_mhsi_qc_grp_db.awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            if(status == MHSI_INT_STATUS_BUSY)
            {
                if(MHSI_CC_IFToQC_IsSegmentReplacementInProgress())
                {
                    MHSI_QC_LOG_INFO1(("Its For Group"));
                    /*
                     * Busy status represents that the same file has been asked for
                     * release - but , QC does not whether its for deleting or
                     * updating the same segment: It can be known by crosschecking
                     * with CC with the below function. If its for replacement QC
                     * can pend on the segment replacement Mutex which will be released
                     * by CC as soon as the segment is replaced. But, its possible
                     * that CC might lock this semaphore for some different segment
                     * also - but, it cant be avoided. This is to make sure that QC
                     * will never return NOT_OK to the user, unless the file is deleted
                     */
                    MHSI_LockSegmentReplacementMutex();
                    status = MHSI_QC_ChangeSegState(
                                                &(f_mhsi_qc_grp_db.segment_state),
                                                MHSI_QC_SEG_STATE_EXEC,
                                                &(f_mhsi_qc_grp_db.user_count),
                                                &(f_mhsi_qc_grp_db.awaiting_release));
                    if(status != MHSI_INT_STATUS_OK)
                    {
                        MHSI_QC_LOG_INFO1(("Its Failed again"));
                    }
                    /*
                    * Releasing mutex soon after acquiring as it is not
                    * advisable for CC to pend on this mutex for long
                    * if the replacement was happening at same time
                 */
                    MHSI_UnLockSegmentReplacementMutex();
                }
                else
                {
                    break;
                }
            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        state_set = (bool)true;

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if(f_mhsi_qc_grp_db_initialised)
        {
            status = MHSI_QC_LockDBMutex(
                                    &(f_mhsi_qc_grp_db.db_mutex));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }

            mutex_locked = (bool)true;
        }
        else
        {
            MHSI_QC_LOG_ERROR(("f_mhsi_qc_grp_db_initialised false."));
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if(MHSI_INT_STATUS_OK == status)
        {
            db_status = DBENGINE_API_BindInt(
               f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
               (int)MHSI_QC_BIND_ELEMENT_1,
               (int)group_id);
        }

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                             f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
                             NULL,
                             group_info,
                             (MHSI_QC_DB_PrepStmtCallBack)
                             MHSI_QC_GetIBSIGrpInfoByGrpIdCallback);
        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                "err_msg:%s", status,
                                MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
        }

        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(&(f_mhsi_qc_grp_db.db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        mutex_locked = (bool)false;
    }while(flag);

    if(mutex_locked)
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(f_mhsi_qc_grp_db.db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(state_set)
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_IdleGroupDB())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_IdleGroupDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }
#endif

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

