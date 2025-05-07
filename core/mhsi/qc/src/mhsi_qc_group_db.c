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
*  File Name                   : mhsi_qc_group_db.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 05/08/2010
*
*  Description                 : This source file implements the functionality
*                                required to operate on Group database.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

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
#define QUERY_GET_GROUP_IDS_PREPARED       (0x00000001U)
#define QUERY_GET_GRP_INFO_FOR_ID_PREPARED (0x00000002U)
#define QUERY_GET_EXPIRATION_TIME_PREPARED (0x00000004U)
/*! @brief  value to check group db mutex initialised or not */
#define MHSI_QC_GRP_DB_MUTEX_INITIALISED   (0x00000008U)
/*! @brief  value to check db open or not */
#define MHSI_QC_GRP_DB_OPEN                (0x80000000U)

/*! @brief  structure used as parameter to obtain event information from c_handle */
typedef struct MHSI_QC_INFO_USING_C_HANDLE_PARAM_TAG
{
    MHSI_API_INPUT_GROUP_INFO_BY_CRID* info_by_crid;
    MHSI_API_CRID_AND_EVENT_INFO* info;
    uint32_t grp_expiration_time;
    uint32_t group_type;
    uint32_t program_id;
    uint32_t event_expiry;
    uint32_t* e_handle;
    int32_t* results;
}MHSI_QC_INFO_USING_C_HANDLE_PARAM;

/*! @brief  structure to maintain group db information */
typedef struct MHSI_QC_GRP_DB_MGMT_TAG
{
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];
    DBENGINE_API_DbContext *dbHandle;
    SYSTEMUTIL_THR_Mutex_t  db_mutex;
    MHSI_QC_SEGMENT_STATE segment_state;
    uint32_t db_state;
    /* Prepared Statements */
    DBENGINE_API_Stmt *stmt_get_grp_ids_and_exp_time;
    DBENGINE_API_Stmt *stmt_get_grp_info_for_grp_id;
    uint8_t user_count;
    bool awaiting_release;
}MHSI_QC_GRP_DB_MGMT;

/*! @brief  structure used as parameter to obtain episode information from binXML */
typedef struct MHSI_QC_GRP_CONTENT_DATA_TAG
{
    uint16_t *episode_id;
    uint32_t program_id;
}MHSI_QC_GRP_CONTENT_DATA;

static MHSI_QC_GRP_DB_MGMT f_mhsi_qc_grp_db = {{NULL_TERMINATOR},NULL, SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE, MHSI_QC_SEG_STATE_IDLE, 0U,
                                                                                                                   0, 0,(uint8_t)0,(bool)false};
static char f_mhsi_qc_get_info_using_c_handle[] =   "SELECT "
                                                    "E.e_handle"
                                                    ",E.event_id"
                                                    ",E.duration"
                                                    ",E.genre_rating"
                                                    ",E.flags"
                                                    " FROM Event as E"
                                                    " WHERE ((E.c_handle =:A)"
                                                    " AND (((E.e_handle & 524287) >:B) AND"
                                                    " (((E.e_handle & 524287) - E.duration) <:C)"
                                                    " AND (((E.e_handle & 524287) + :D - E.duration) >=:E)))"
                                                    " LIMIT 1;";
/* this can be limited by binding value: doing as it is one */

static char f_mhsi_qc_query_get_grp_ids_and_exp_time[] = "SELECT g_handle, group_type, group_expiration "
                                                         "FROM Groups WHERE "
                                                         "group_type =:A LIMIT :B OFFSET :C;";

static char f_mhsi_qc_query_get_grp_info_for_grp_id[] = "SELECT group_expiration, group_type, binxml_fragment "
                                                        "FROM Groups WHERE g_handle =:A;";

static bool f_mhsi_qc_grp_db_initialised = (bool)false;

extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

typedef enum MHSI_QC_QUERY_TYPE_GRP_DB_TAG
{
    MHSI_QC_QUERY_TYPE_UNDEF,
    MHSI_QC_QUERY_TYPE_GET_INFO_C_HANDLE,
    MHSI_QC_QUERY_TYPE_GET_GRP_ID_EXP_TIME,
    MHSI_QC_QUERY_TYPE_GET_GRP_INFO,
    MHSI_QC_QUERY_TYPE_LASTVALUE
}MHSI_QC_QUERY_TYPE_GRP_DB;

static MHSI_QC_QUERY f_mhsi_qc_query_dir_db[] = {
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_UNDEF,
        NULL
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_INFO_C_HANDLE,
        f_mhsi_qc_get_info_using_c_handle
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_GRP_INFO,
        f_mhsi_qc_query_get_grp_ids_and_exp_time
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_GRP_INFO,
        f_mhsi_qc_query_get_grp_info_for_grp_id
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_LASTVALUE,
        NULL
    }
};

MHSI_INT_STATUS MHSI_QC_GetEvtInfoUsingContentHandleCallback(
                                                    void* p_arg,
                                                    int32_t argc,
                                                    const char** str_val,
                                                    const int32_t* str_len,
                                                    const int32_t* int_val,
                                                    void* result);
MHSI_INT_STATUS MHSI_QC_GetEventInfoByCRIDCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

static MHSI_INT_STATUS MHSI_QC_GetEvtInfoUsingContentHandle(
                                        const MHSI_QC_GROUP_MEMBER_TYPE* member,
                                        void* arg);

MHSI_INT_STATUS MHSI_QC_GetExpirationTimeCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result);

MHSI_INT_STATUS MHSI_QC_GetListOfGroupsCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result);

static MHSI_INT_STATUS MHSI_QC_IdleGroupDB(void);

MHSI_INT_STATUS MHSI_QC_GetEHandleUsingCHandleCallback(
                                                       void* arg,
                                                       int32_t argc,
                                                       const char** str_val,
                                                       const int32_t* str_len,
                                                       const int32_t* int_val,
                                                       void* result);

static MHSI_INT_STATUS MHSI_QC_GetEHandleUsingCHandle(
                                        const MHSI_QC_GROUP_MEMBER_TYPE* member,
                                        void* arg);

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
            MHSI_QC_LOG_ERROR(("MHSI_CC_IFToQC_GetFile() failed 0x%X", status));
            break;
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
                 f_mhsi_qc_query_dir_db[MHSI_QC_QUERY_TYPE_GET_GRP_ID_EXP_TIME].query_string,
                 -1,
                 &(f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time),
                 NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare status:"
                         "QUERY_GET_GROUP_IDS :%d\t %s",
                         db_status, MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));

            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_SET_DB_ELEMENT_STATE(
                                f_mhsi_qc_grp_db.db_state,
                                QUERY_GET_GROUP_IDS_PREPARED);


        db_status = DBENGINE_API_Prepare(
                 f_mhsi_qc_grp_db.dbHandle,
                 f_mhsi_qc_query_dir_db[MHSI_QC_QUERY_TYPE_GET_GRP_INFO].query_string,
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

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventInfoByCRIDCallback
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
MHSI_INT_STATUS MHSI_QC_GetEventInfoByCRIDCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_QC_INFO_USING_C_HANDLE_PARAM* c_han_param;
    char** fragment = NULL;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventInfoByCRIDCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT group_expiration, group_type, binxml_fragment
     * FROM Groups WHERE g_handle =:A;
     */

    str_val = str_val;
    argc    = argc;

    c_han_param = (MHSI_QC_INFO_USING_C_HANDLE_PARAM*)p_arg;

    fragment = (char**)result;

    *fragment = NULL;

    c_han_param->grp_expiration_time = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];

    c_han_param->group_type = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

    *fragment = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_2] + 1U);

    if(*fragment)
    {
        memcpy(*fragment,
               str_val[MHSI_QC_RESULT_ELEMENT_2],
               (size_t)str_len[MHSI_QC_RESULT_ELEMENT_2]);

        (*fragment)[str_len[MHSI_QC_RESULT_ELEMENT_2]] = NULL_TERMINATOR;
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetEventInfoByCRID
 ******************************************************************************/
 /*!
 *  @brief          This function retrieves event information for the given
 *                  group type and group id, or, the input combination of
 *                  group type, group id and program id.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEventInfoByCRID(
                                        MHSI_API_INPUT_GROUP_INFO_BY_CRID* info_by_crid,
                                        MHSI_API_CRID_AND_EVENT_INFO* evt_info,
                                        uint8_t* num_of_results)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_INFO_USING_C_HANDLE_PARAM* c_han_param = NULL;
    MHSI_QC_GROUP_SCHEMA_FIELDS group;
    MHSI_QC_BINXML_PARAM binxml_param;
    char* binxml_fragment = NULL;
    int32_t results = 0;
    uint32_t group_id = 0U;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventInfoByCRID");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        *num_of_results = (uint8_t)0;

        status = MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_grp_db.segment_state),
                                    MHSI_QC_SEG_STATE_EXEC,
                                    &(f_mhsi_qc_grp_db.user_count),
                                    &(f_mhsi_qc_grp_db.awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            if(status == MHSI_INT_STATUS_BUSY)
            {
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
                if(MHSI_CC_IFToQC_IsSegmentReplacementInProgress())
                {
                    MHSI_QC_LOG_INFO1(("Its For Group"));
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
            switch(info_by_crid->selection)
            {
                case MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID:
                {
                    group_id = (info_by_crid->element.req_by_grp_id->group_id);
                }
                break;

                case MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_AND_PROG_IDS:
                {
                    group_id = (info_by_crid->element.req_by_grp_and_prog_ids->group_id);
                }
                break;

                default:
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    MHSI_QC_LOG_ERROR(("Irrelevant alternative."));
                }
                break;

            }

            db_status = DBENGINE_API_BindInt(
                           f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
                           (int)MHSI_QC_BIND_ELEMENT_1,
                           (int)group_id);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            c_han_param = (MHSI_QC_INFO_USING_C_HANDLE_PARAM*)MHSI_QC_MALLOC(sizeof(MHSI_QC_INFO_USING_C_HANDLE_PARAM));

            if(!c_han_param)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
                break;
            }

            c_han_param->info = evt_info;
            c_han_param->info_by_crid = info_by_crid;
            c_han_param->results = &results;
            c_han_param->e_handle = NULL;

            status = MHSI_QC_DB_ExecPrepStmt(
                                         f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
                                         (void*)c_han_param,
                                         &binxml_fragment,
                                         (MHSI_QC_DB_PrepStmtCallBack)
                                                MHSI_QC_GetEventInfoByCRIDCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                break;
            }

            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(f_mhsi_qc_grp_db.db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                if(binxml_fragment)
                {
                    MHSI_QC_FREE(binxml_fragment);
                    binxml_fragment = NULL;
                }
                break;
            }

            mutex_locked = (bool)false;

            if(binxml_fragment)
            {
                c_han_param->e_handle = (uint32_t*)MHSI_QC_MALLOC(
                                        (uint32_t)((info_by_crid->num_of_events) * sizeof(uint32_t)));

                if(c_han_param->e_handle)
                {
                    group.group_cb = (MHSI_QC_BINXML_GRP_CB)MHSI_QC_GetEvtInfoUsingContentHandle;
                    group.user_param = c_han_param;

                    binxml_param.tag = NULL;

                    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_GROUP;

                    binxml_param.binxml_output.grp_schema_output = &group;
                    group.required_fields = MHSI_QC_GRP_SCHEMA_FIELD_MEMBER;

                    status = MHSI_QC_DecodeBinXML(
                                        binxml_fragment,
                                        &binxml_param);

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
                    }

                    MHSI_QC_FREE(c_han_param->e_handle);
                }

                else
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
                }

                MHSI_QC_FREE(binxml_fragment);

            }

            if((uint16_t)results > (info_by_crid->start_index))
            {
                *num_of_results = (uint8_t)results - (uint8_t)(info_by_crid->start_index);
                 status = MHSI_INT_STATUS_OK;
            }

            else
            {
                *num_of_results = (uint8_t)0;
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            }

        }

    }while(flag);

    if(c_han_param)
    {
        MHSI_QC_FREE(c_han_param);
    }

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

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEvtInfoUsingContentHandleCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_get_info_using_c_handle.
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
MHSI_INT_STATUS MHSI_QC_GetEvtInfoUsingContentHandleCallback(
                                                        void* p_arg,
                                                        int32_t argc,
                                                        const char** str_val,
                                                        const int32_t* str_len,
                                                        const int32_t* int_val,
                                                        void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_INFO_USING_C_HANDLE_PARAM* param;
    MHSI_API_CRID_AND_EVENT_INFO* info;
    uint32_t seg_start_time;
    int32_t actual_result_cnt = 0;
    int32_t col_index;
    uint32_t *results = (uint32_t *)result;
    uint32_t             s_handle;
    MHSI_API_SERVICE_REF sref;
    bool service_valid = true;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEvtInfoUsingContentHandleCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT E.e_handle,E.event_id,E.duration,E.genre_rating,E.flags
     * FROM Event as E
     * WHERE ((E.c_handle =:A) AND
     * (((E.e_handle & 524287) >:B) AND
     * (((E.e_handle & 524287) - E.duration) <:C)AND
     * (((E.e_handle & 524287) + :D - E.duration) >=:E)));
     *
     */

    str_val = str_val;
    str_len = str_len;


    do
    {
        param = (MHSI_QC_INFO_USING_C_HANDLE_PARAM*)p_arg;

        if(*(param->results) >= (int32_t)(param->info_by_crid->start_index))
        {
            actual_result_cnt = *(param->results) - (int32_t)(param->info_by_crid->start_index);

            info = param->info;

            info += (uint32_t)actual_result_cnt;

            seg_start_time = (uint32_t)(*results);

            for(col_index = 0; col_index < argc; col_index++)
            {
                switch(col_index)
                {
                    case MHSI_QC_RESULT_ELEMENT_0:
                    {
                        s_handle = ((uint32_t)int_val[col_index] >> SERVICE_HDL_INDEX_SHIFT);
                        if (true == MHSI_CFG_UsingServiceKeyReference())
                        {
                            MHSI_QC_LOG_WARN(("Not supported to return service key reference for this scenario. See MHSI_USE_SERVICE_KEY_AS_REF"));
                            status = MHSI_INT_STATUS_NOT_OK;
                        }
                        else
                        {
                            status = MHSI_QC_GetServiceRefByHdl(s_handle, &sref);
                        }

                        if (MHSI_INT_STATUS_OK == status)
                        {
                            param->e_handle[actual_result_cnt] = (uint32_t)int_val[col_index];
                            info->serv_ref.service_id = sref.service_id;
                            info->serv_ref.ts_id      = sref.ts_id;
                            info->serv_ref.network_id = sref.network_id;
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("Service bearing s_handle %u is not part of the bouquet.", s_handle));
                            service_valid = false;
                        }
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_1:
                    {
                        info->event_id = (uint16_t)int_val[col_index];
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_2:
                    {
                        info->duration = (uint32_t)int_val[col_index];

                         MHSI_QC_COMPUTE_START_TIME(
                                                info->start_date_time,
                                                param->e_handle[actual_result_cnt],
                                                seg_start_time,
                                                info->duration)
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_3:
                    {
                        info->event_rating = (uint8_t)((uint32_t)int_val[col_index] & (uint8_t)0xFF);

                        info->content_nibbles = (uint8_t)(((uint32_t)int_val[col_index] >> CONTENT_NIBBLES_SHIFT)
                                                                                & (uint8_t)0xFF);

                        info->program_expiration_time = param->event_expiry;

                        info->program_id = param->program_id;

                        info->group_type = (MHSI_API_GROUP_TYPE)param->group_type;

                        switch(param->info_by_crid->selection)
                        {
                            case MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_ID:
                            {
                                info->group_id = (param->info_by_crid->element.req_by_grp_id->group_id);
                            }
                            break;

                            case MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_AND_PROG_IDS:
                            {
                                info->group_id = (param->info_by_crid->element.req_by_grp_and_prog_ids->group_id);
                            }
                            break;

                            default:
                            {
                                MHSI_QC_LOG_ERROR(("Irrelevant alternative."));
                            }
                            break;

                        }

                        info->group_expiration_time = param->grp_expiration_time;

                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_4:
                    {
                        info->user_nibbles = (uint8_t)((uint32_t)int_val[col_index] & USER_NIBBLES_MASK);
                    }
                    break;

                    default:
                    {
                        ;
                    }
                    break;
                }

                if(!service_valid)
                {
                    break;
                }
            }

            if(col_index < argc)
            {
                status = MHSI_INT_STATUS_OK;
                break;
            }
        }

        *(param->results) += 1;

        actual_result_cnt = *(param->results) - (int32_t)(param->info_by_crid->start_index);

        if((uint8_t)(actual_result_cnt) == (param->info_by_crid->num_of_events))
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }

        else
        {
            status = MHSI_INT_STATUS_OK;
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventInfoByCRID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on the
 *                  content reference found in the group binxml fragment.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetEvtInfoUsingContentHandle(
                                        const MHSI_QC_GROUP_MEMBER_TYPE* member,
                                        void* arg)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    int32_t gs_handle[2] = { -1, -1};
    MHSI_QC_INFO_USING_C_HANDLE_PARAM* param;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    uint32_t start_time = 0U;
    uint32_t end_time = 0x000FFFFFU;
    uint32_t seg_start_time = 0U;
    int32_t prev_result_cnt = 0;
    int32_t new_result_cnt = 0;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEvtInfoUsingContentHandle");
    MHSI_QC_LOG_FN_ENTRY();

    param = (MHSI_QC_INFO_USING_C_HANDLE_PARAM*)arg;

    do
    {
        /*
         * If the request type is
         * MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_AND_PROG_IDS,
         * then, there is no need to get the event information unless
         * the program identifiers, given and obtained from the group
         * binxml fragment, match.
         */

        if(MHSI_API_EVENT_INFO_BY_CRID_ALTERNATIVE_BY_GRP_AND_PROG_IDS ==
                                                    param->info_by_crid->selection)
        {
            if(param->info_by_crid->element.req_by_grp_and_prog_ids->program_id !=
                                                                member->program_id)
            {
                status = MHSI_INT_STATUS_OK;
                break;
            }

        }

        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_KEY;
        slot_crit.db_crit.key = member->content_handle;
        slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        MHSI_QC_LOG_INFO1(("content_handle: %d | program_id: %u | expiry: %u",
                            member->content_handle,
                            member->program_id,
                            member->expiry));

        status = MHSI_QC_FetchDB(
                            MHSI_INT_FILE_TYPE_EVENT,
                            &db_slot,
                            &slot_crit,
                            (MHSI_CC_FILE_INFO*)NULL);

        /*
         * It is foreseeable that one, or more, of the future segments
         * may not have been acquired depending on the configuration.
         * But, failure to fetch one such segment need not halt the
         * decoding of the group binxml fragment and hence, the status
         * is reset to MHSI_INT_STATUS_OK.
         */

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
            status = MHSI_INT_STATUS_OK;
            break;
        }

        MHSI_QC_LOG_INFO3(("File: %s", db_slot->db_mgmt.file_name));
        seg_start_time = db_slot->db_mgmt.start_date_time;

        /*
         * The duration over which the file spans is checked against the bounds
         * of the given time window, if a window is specified.
         */

        if((param->info_by_crid->start_time)
            &&
           (param->info_by_crid->end_time))
        {
            if(!((param->info_by_crid->end_time >= db_slot->db_mgmt.start_date_time)
                 &&
                 (param->info_by_crid->start_time <= db_slot->db_mgmt.end_date_time)))
            {
                status = MHSI_INT_STATUS_OK;
                break;
            }

            MHSI_QC_LOG_INFO2(("Window - Start_time: %u | end_time: %u",
                               param->info_by_crid->start_time,
                               param->info_by_crid->end_time));

            start_time = (param->info_by_crid->start_time) - seg_start_time;

            end_time = (param->info_by_crid->end_time) - seg_start_time;
        }
        MHSI_QC_LOG_INFO1(("DB slot - user_count: %u File: %s",
                                db_slot->user_count,
                                db_slot->db_mgmt.file_name));
        status = MHSI_QC_LockDBMutex(
                                &(db_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        MHSI_QC_LOG_INFO3(("Check if query is prepared."));

        if((uint32_t)false == (MHSI_QC_GET_DB_ELEMENT_STATE(
                                                        db_slot->prep_state,
                                                        QUERY_GET_INFO_USING_C_HANDLE_PREPARED)))
        {
            db_status = DBENGINE_API_Prepare(
                                    db_slot->db_handle,
                                    f_mhsi_qc_query_dir_db[MHSI_QC_QUERY_TYPE_GET_INFO_C_HANDLE].query_string,
                                    -1,
                                    &(db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle),
                                    NULL);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("DBENGINE_API_Prepare failed.Error : %s", MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_SET_DB_ELEMENT_STATE(
                                    db_slot->prep_state,
                                    QUERY_GET_INFO_USING_C_HANDLE_PREPARED);
        }

        db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle,
                            (int)MHSI_QC_BIND_ELEMENT_1,
                            (int)member->content_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle,
                            (int)MHSI_QC_BIND_ELEMENT_2,
                            (int)start_time);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle,
                            (int)MHSI_QC_BIND_ELEMENT_3,
                            (int)end_time);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if(MHSI_API_FILTER_WINDOW_EVENTS_SKIP_PRESENT_EVENT
                                == (param->info_by_crid->event_filter))
        {
            start_time = param->info_by_crid->start_time;
        }

        else
        if(MHSI_API_FILTER_WINDOW_EVENTS_NO_FILTER
                            == (param->info_by_crid->event_filter))
        {
            start_time = 0U;
        }

        else
        {
            MHSI_QC_LOG_ERROR(("Inapplicable Filter Criterion."));
        }

        db_status = DBENGINE_API_BindInt(
                        db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle,
                        (int)MHSI_QC_BIND_ELEMENT_4,
                        (int)(db_slot->db_mgmt.start_date_time));

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_4 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindInt(
                        db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle,
                        (int)MHSI_QC_BIND_ELEMENT_5,
                        (int)start_time);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_5 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        param->event_expiry = member->expiry;
        param->program_id = member->program_id;

        if(*(param->results) >= (int32_t)(param->info_by_crid->start_index))
        {
            prev_result_cnt = *(param->results) - (int32_t)(param->info_by_crid->start_index);
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_c_handle,
                            (void*)arg,
                            &(db_slot->db_mgmt.start_date_time),
                            (MHSI_QC_DB_PrepStmtCallBack)
                                    MHSI_QC_GetEvtInfoUsingContentHandleCallback);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                "err_msg:%s", status,
                                MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            break;
        }

        MHSI_QC_LOG_INFO1(("End CntHdl cnt %u File %s",
                    db_slot->user_count,
                    db_slot->db_mgmt.file_name));
        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(db_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        mutex_locked = (bool)false;

        status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot);

        db_slot = NULL;

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                status));
            break;
        }

        if(*(param->results) >= (int32_t)(param->info_by_crid->start_index))
        {
            new_result_cnt = *(param->results) - (int32_t)(param->info_by_crid->start_index);
        }

        MHSI_QC_LOG_INFO2(("prev_result_count: %u | new_result_count: %u",
                           prev_result_cnt,
                           new_result_cnt));

        for(prev_result_cnt = prev_result_cnt ; prev_result_cnt < new_result_cnt; prev_result_cnt++)
        {
            status = MHSI_QC_GetStringHandle(
                                seg_start_time,
                                param->e_handle[prev_result_cnt],
                                gs_handle);

            param->info[prev_result_cnt].event_name[0] = NULL_TERMINATOR;
            param->info[prev_result_cnt].event_name[1] = NULL_TERMINATOR;
            param->info[prev_result_cnt].event_name_length = (uint16_t)0;

            if(MHSI_INT_STATUS_OK == status)
            {
                status = MHSI_QC_GetString(
                            MHSI_QC_STRING_TYPE_EVENT_NAME,
                            gs_handle[0],
                            param->info[prev_result_cnt].event_name,
                            NULL,
                            &(param->info[prev_result_cnt].event_name_length));

            }

            MHSI_QC_LOG_INFO2(("event_name: %s",
                                param->info[prev_result_cnt].event_name));

            MHSI_QC_LOG_INFO2(("event_name_length: %u ",
                                param->info[prev_result_cnt].event_name_length));

            MHSI_QC_LOG_INFO2(("serv_key: %u | event_id: %u | duration: %u",
                                ((uint32_t)param->e_handle[prev_result_cnt] >> SERVICE_HDL_INDEX_SHIFT),
                                param->info[prev_result_cnt].event_id,
                                param->info[prev_result_cnt].duration));

            MHSI_QC_LOG_INFO2(("start_date_time: %u | event_rating: %u",
                                param->info[prev_result_cnt].start_date_time,
                                param->info[prev_result_cnt].event_rating));

            MHSI_QC_LOG_INFO2(("event_genre: %u | event_content: %u",
                               param->info[prev_result_cnt].content_nibbles,
                               param->info[prev_result_cnt].user_nibbles));

            status = MHSI_INT_STATUS_OK;
        }

        /*
         * Once the required number of results are found, the decoding of the
         * fragment is stopped.
         */
        if((uint8_t)new_result_cnt == (param->info_by_crid->num_of_events))
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }while(flag);

    if(db_slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetExpirationTimeCallback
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
MHSI_INT_STATUS MHSI_QC_GetExpirationTimeCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results)
/******************************************************************************/
{
    int32_t* grp_exp_time;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetExpirationTimeCallback");
    MHSI_QC_LOG_FN_ENTRY();

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    p_arg = p_arg;
    /*
     * SELECT group_expiration, group_type, binxml_fragment
     * FROM Groups WHERE g_handle =:A;
     */

    grp_exp_time = results;
    /* MHSI_QC_RESULT_ELEMENT_0 is the group_expiration. */
    *grp_exp_time = int_val[MHSI_QC_RESULT_ELEMENT_0];

     MHSI_QC_LOG_INFO1(("*grp_exp_time %u\n", *grp_exp_time));

     MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetExpirationTime");
    MHSI_QC_LOG_FN_ENTRY();
    do
    {
        *group_expiration_time = 0U; /* default value*/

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
                                         (void*)NULL,
                                         (int32_t*)group_expiration_time,
                                         (MHSI_QC_DB_PrepStmtCallBack)
                                                MHSI_QC_GetExpirationTimeCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
            }

        }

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

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetMemberDataByGrpId
 *****************************************************************************/
 /*!
 *  @brief          This function fetches member data (episode information)
 *                  found in the group binxml fragment.
 *
 *  @param[in]      member - member data used to populate user structure
 *
 *  @param[in/out]  arg - pointer to which the member data is to be populated.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetMemberDataByGrpId(
                                        const MHSI_QC_GROUP_MEMBER_TYPE* member,
                                        void* arg)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_GRP_CONTENT_DATA* episodes;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetMemberDataByGrpId");
    MHSI_QC_LOG_FN_ENTRY();

    if(0U != member->episode_num)
    {
        episodes = (MHSI_QC_GRP_CONTENT_DATA *)arg;

        if(member->program_id == episodes->program_id)
        {
            *(episodes->episode_id) = member->episode_num;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}


/******************************************************************************
 *  Function Name : MHSI_QC_GetGrpInfoByGrpIdCallback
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
static MHSI_INT_STATUS MHSI_QC_GetGrpInfoByGrpIdCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    char** fragment = NULL;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetGrpInfoByGrpIdCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT group_expiration, group_type, binxml_fragment
     * FROM Groups WHERE g_handle =:A;
     */

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    p_arg   = p_arg;
    int_val = int_val;

    fragment = (char**)result;

    *fragment = NULL;

    *fragment = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_2] + 1U);

    if(*fragment)
    {
        memcpy(*fragment,
               str_val[MHSI_QC_RESULT_ELEMENT_2],
               (size_t)str_len[MHSI_QC_RESULT_ELEMENT_2]);

        (*fragment)[str_len[MHSI_QC_RESULT_ELEMENT_2]] = NULL_TERMINATOR;
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_GROUP_SCHEMA_FIELDS group;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_GRP_CONTENT_DATA episode_data;
    char* binxml_fragment = NULL;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetGrpInfoByGrpId");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(NULL == grp_info)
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
                                         &binxml_fragment,
                                         (MHSI_QC_DB_PrepStmtCallBack)
                                         MHSI_QC_GetGrpInfoByGrpIdCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
            }

            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(f_mhsi_qc_grp_db.db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                if(binxml_fragment)
                {
                    MHSI_QC_FREE(binxml_fragment);
                    binxml_fragment = NULL;
                    break;
                }
            }

            mutex_locked = (bool)false;

            if(binxml_fragment)
            {
                if(grp_sch_field & MHSI_QC_GRP_SCHEMA_FIELD_MEMBER)
                {
                    episode_data.program_id = program_id;
                    episode_data.episode_id = &(grp_info->episode_num);

                    group.group_cb = (MHSI_QC_BINXML_GRP_CB)MHSI_QC_GetMemberDataByGrpId;
                    group.user_param = &episode_data;
                }
                else if(grp_sch_field & MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER)
                {
                    group.group_cb = NULL;
                    group.user_param = NULL;
                }
                else
                {
                    /* to be added for specific group schema field if needed */
                }

                grp_info->season_num = 0U;
                grp_info->episode_num = 0U;

                group.season_num = 0U;
                group.group_identifier[0] = '\0';
                group.required_fields = grp_sch_field;
                binxml_param.tag = NULL;
                binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_GROUP;
                binxml_param.binxml_output.grp_schema_output = &group;

                status = MHSI_QC_DecodeBinXML(
                                    binxml_fragment,
                                    &binxml_param);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
                    break;
                }
                else
                {
                    grp_info->season_num = group.season_num;
                    strncpy(grp_info->group_identifier, group.group_identifier, (sizeof(grp_info->group_identifier)-1U));
                    grp_info->group_identifier[MHSI_API_MAX_GROUP_IDENTIFIER_LENGTH-1] = '\0';
                }
            }
        }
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

    if(binxml_fragment)
    {
        MHSI_QC_FREE(binxml_fragment);
        binxml_fragment = NULL;
    }

    if(state_set)
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_IdleGroupDB())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_IdleGroupDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetListOfGroupsCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_get_grp_ids_and_exp_time.
 *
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
MHSI_INT_STATUS MHSI_QC_GetListOfGroupsCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_GROUP_INFO* group_info;
    int32_t *results = (int32_t *)result;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetListOfGroupsCallback");
    MHSI_QC_LOG_FN_ENTRY();

   /*
    * SELECT g_handle, group_type, group_expiration
    * FROM Groups WHERE group_type =:A LIMIT :B OFFSET :C;
    */

    str_val = str_val;
    str_len = str_len;
    argc    = argc;

    group_info = (MHSI_API_GROUP_INFO*)p_arg;
    group_info += *results;

    group_info->group_id = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];

    group_info->group_type = (MHSI_API_GROUP_TYPE)int_val[MHSI_QC_RESULT_ELEMENT_1];

    group_info->group_expiration_time = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

    *results += 1;

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetListOfGroups
 *****************************************************************************/
 /*!
 *  @brief          This function is used to fetch, from the group db, a list
 *                  of the group identifiers and expiration times pertaining
 *                  to the groups of the sought group type.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetListOfGroups(
                                const MHSI_API_INPUT_GRP_LIST_FOR_GRP_TYPE* group_type,
                                MHSI_API_GROUP_INFO* group_info,
                                uint8_t* num_of_results)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    int32_t results = 0;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetListOfGroups");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        *num_of_results = (uint8_t)0;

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
                   f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time,
                   (int)MHSI_QC_BIND_ELEMENT_1,
                   (int)(group_type->group_type));

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                   f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time,
                   (int)MHSI_QC_BIND_ELEMENT_2,
                   (int)(group_type->num_of_groups));

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                   f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time,
                   (int)MHSI_QC_BIND_ELEMENT_3,
                   (int)(group_type->start_index));

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                                         f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time,
                                         (void*)group_info,
                                         &results,
                                         (MHSI_QC_DB_PrepStmtCallBack)
                                                MHSI_QC_GetListOfGroupsCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                break;
            }


            *num_of_results = (uint8_t)results;

            if((uint8_t)0 == *num_of_results)
            {
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            }

        }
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

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
                                    QUERY_GET_GROUP_IDS_PREPARED)) == QUERY_GET_GROUP_IDS_PREPARED)
                {
                    db_status = DBENGINE_API_Finalize(
                                            f_mhsi_qc_grp_db.stmt_get_grp_ids_and_exp_time);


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
                                            QUERY_GET_GROUP_IDS_PREPARED);
                }

                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    f_mhsi_qc_grp_db.db_state,
                                    QUERY_GET_GRP_INFO_FOR_ID_PREPARED)) == QUERY_GET_GRP_INFO_FOR_ID_PREPARED)
                {
                    db_status = DBENGINE_API_Finalize(
                                            f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id);


                    if(DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize:"
                                         "f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id:"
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
 *  Function Name : MHSI_QC_GetEHandleUsingCHandleCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_get_info_using_c_handle.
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

MHSI_INT_STATUS MHSI_QC_GetEHandleUsingCHandleCallback(
                                                       void* arg,
                                                       int32_t argc,
                                                       const char** str_val,
                                                       const int32_t* str_len,
                                                       const int32_t* int_val,
                                                       void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *user_param =
                            (MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *)arg;
    MHSI_QC_DB_SLOT *db_slot = (MHSI_QC_DB_SLOT *)result;
    uint32_t e_handle = 0U;
    char* fragment = NULL;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_CONTENT_SCHEMA_FIELDS content;
    uint32_t ii = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEHandleUsingCHandleCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
        "SELECT"
        " binxml_fragment"
        " FROM"
        " Content"
        " WHERE c_handle = :A ;";
    */
    str_val = str_val;
    str_len = str_len;
    argc    = argc;

    /*
     * The content binxml has an array of child e_handles.
     * Instead of the earlier method of using the join on Event and Content table
     * on the c_handle, we now decode the binxml_fragment in the Content table
     * to get e_handles. This gives a better performance during series/show booking.
     */
    if(str_val[MHSI_QC_RESULT_ELEMENT_0])
    {
        fragment = (char*)MHSI_QC_MALLOC(
                                (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_0] + 1U);
        if(NULL != fragment)
        {
            binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
            binxml_param.tag = NULL;
            binxml_param.binxml_output.content_schema_output = &content;

            content.event_handle_index = -1;
            content.required_fields = MHSI_QC_CONT_SCHEMA_FIELD_FLAGS;
            memset(
                &(content.program_id),
                0xFF,
                sizeof(MHSI_QC_PROGRAM_ID_TYPE));

            memcpy(fragment,
                   str_val[MHSI_QC_RESULT_ELEMENT_0],
                   (size_t)str_len[MHSI_QC_RESULT_ELEMENT_0]);

            fragment[str_len[MHSI_QC_RESULT_ELEMENT_0]] = NULL_TERMINATOR;

            status = MHSI_QC_DecodeBinXML(
                                fragment,
                                &binxml_param);

            if(status == MHSI_INT_STATUS_OK)
            {
                if(content.event_handle_index != -1)
                {
                    for (ii = 0U; ii <= content.event_handle_index; ++ii)
                    {
                        e_handle = content.event_handle[ii];

                        user_param->res_e_handle[*(user_param->num_of_results)].e_handle = e_handle;
                        user_param->res_e_handle[*(user_param->num_of_results)].seg_start_time = db_slot->db_mgmt.start_date_time;
                        user_param->res_e_handle[*(user_param->num_of_results)].seg_end_time = db_slot->db_mgmt.end_date_time;
                        user_param->res_e_handle[*(user_param->num_of_results)].cache.is_valid = true;
                        user_param->res_e_handle[*(user_param->num_of_results)].cache.episode_num = user_param->episode_num;
                        /* increment the result count */
                        (*user_param->num_of_results) += 1u;
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("No e_handles found for given c_handle"));
                }
            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
            }
            MHSI_QC_FREE(fragment);
        }
        else
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_FilterEHandleCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_get_info_using_c_handle.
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
static MHSI_INT_STATUS MHSI_QC_FilterEHandleCallback(  void* arg,
                                                       int32_t argc,
                                                       const char** str_val,
                                                       const int32_t* str_len,
                                                       const int32_t* int_val,
                                                       void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *user_param =
                            (MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *)arg;
    MHSI_QC_DB_SLOT *db_slot = (MHSI_QC_DB_SLOT *)result;
    uint32_t e_handle = 0U;
    uint32_t duration = 0U;
    uint32_t event_start_time = 0U;
    uint32_t event_end_time = 0U;
    bool is_event_in_window = false;
    MHSI_API_SERVICE_REF sref;
    uint16_t             skey;
    uint32_t             s_handle = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FilterEHandleCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
        "SELECT "
            "E.e_handle, "
            "E.duration "
        "FROM Event "
        "WHERE E.e_handle=:A;"
    */
    str_val = str_val;
    str_len = str_len;
    argc    = argc;

    e_handle = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
    duration = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

    /*
     * Have to validate the corresponding service whether it exists in the
     * bouquet or not. To exclude/include service/s based on the properties
     * i.e., HIDDEN_SERVICE, ADULT_SERVICE, etc, once the below function
     * call returns OK, service_flags has to be validated.
     * Since currently API itself doesn't provide this in its input
     * param_bag, this functionality is not supported.
     */
    s_handle = (e_handle >> SERVICE_HDL_INDEX_SHIFT);
    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        status = MHSI_QC_GetServiceKeyByHdl(s_handle, &skey);
    }
    else
    {
        status = MHSI_QC_GetServiceRefByHdl(s_handle, &sref);
    }

    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_INFO1(("s_handle %u is not part of the bouquet. Discard e_handle = %u",
                           (e_handle >> SERVICE_HDL_INDEX_SHIFT),
                           e_handle));
    }
    else
    {
        MHSI_QC_COMPUTE_START_TIME(event_start_time,
                                   e_handle,
                                   db_slot->db_mgmt.start_date_time,
                                   duration)

        event_end_time = event_start_time + duration;

        is_event_in_window = false;

        /* check if event belongs to the given window duration */
        if ((user_param->group_request->request_type == MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_TIME_WINDOW) ||
            (user_param->group_request->request_type == MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID_TIME_WINDOW))
        {
            if ((event_end_time > user_param->group_request->window_start_time) &&
                (event_start_time < user_param->group_request->window_end_time))
            {
                is_event_in_window = true;
            }
        }
        else
        {
            /* if no window is specified, include it by default */
            is_event_in_window = true;
        }

        if(true == is_event_in_window)
        {
            /* if clients has specified an offset from which to fetch results, decrement offset and skip event */
            if (user_param->group_request->start_offset != 0u)
            {
                MHSI_QC_LOG_INFO1(("Start offset specified. Skip e_handle = %u",e_handle));
                user_param->group_request->start_offset -= 1u;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Save e_handle = %u from Content binxml_fragment", e_handle));

                user_param->res_e_handle[*(user_param->num_of_results)].e_handle = e_handle;
                user_param->res_e_handle[*(user_param->num_of_results)].seg_start_time = db_slot->db_mgmt.start_date_time;
                user_param->res_e_handle[*(user_param->num_of_results)].seg_end_time = db_slot->db_mgmt.end_date_time;
                user_param->res_e_handle[*(user_param->num_of_results)].cache.is_valid = true;
                user_param->res_e_handle[*(user_param->num_of_results)].cache.episode_num = user_param->episode_num;
                /* increment the result count */
                (*user_param->num_of_results) += 1u;
            }
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Event not in specified time window. Skip e_handle = %u",e_handle));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_FilterValidEHandles
 *****************************************************************************/
 /*!
 *  @brief          Keep e_handle if it belong to a service in the bouquet and
 *                  lies in the specified time window. Discard otherwise.
 *
 *  @param[in]      db_slot         - db slot of the event segment.
 *  @param[in]      in_user_param   - un-filtered e_hanldes
 *  @param[out]     out_user_param  - filtered e_handles
 *
 *  @return         MHSI_INT_STATUS_OK if no error.
 *                  MHSI_INT_STATUS_NOT_OK otherwise.
 *****************************************************************************/
static MHSI_INT_STATUS  MHSI_QC_FilterValidEHandles(MHSI_QC_DB_SLOT *db_slot,
                                                    const MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *in_user_param,
                                                    MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *out_user_param)
{
    uint32_t ii;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FilterValidEHandles");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_PrepEventStmtEx(db_slot,
                                     MHSI_QC_QUERY_TYPE_EX_GET_BASIC_EVENT_BY_E_HANDLE);
    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_PrepEventStmtEx failed: Status=%d",
                           status));
    }
    else
    {
        for(ii = 0U; ii < *(in_user_param->num_of_results); ii++)
        {
            db_status = DBENGINE_API_BindInt(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_basic_event_by_e_handle,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (int)in_user_param->res_e_handle[ii].e_handle);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            }
            else
            {
                status = MHSI_QC_DB_ExecPrepStmt(
                                        db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_basic_event_by_e_handle,
                                        (void*)out_user_param,
                                        (void*)db_slot,
                                        (MHSI_QC_DB_PrepStmtCallBack)
                                                MHSI_QC_FilterEHandleCallback);
                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                        "err_msg:%s", status,
                                        MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                }
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_GetEHandleUsingCHandle
 *****************************************************************************/
 /*!
 *  @brief          This function fetches e_handle for the corresponding
 *                  matching c_handle.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetEHandleUsingCHandle(
                                        const MHSI_QC_GROUP_MEMBER_TYPE* member,
                                        void* arg)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *user_param =
                            (MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM *)arg;
    MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM temp_user_params;
    uint32_t temp_num_of_results = 0U;
    bool mutex_locked = (bool)false;
    bool flag = false;
    uint32_t loop_ctr = 0U;
    bool is_chandle_found = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEHandleUsingCHandle");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_KEY;
        slot_crit.db_crit.key = member->content_handle;
        slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        MHSI_QC_LOG_INFO1(("content_handle: %d | program_id: %u | expiry: %u | episode_num: %u",
                            member->content_handle,
                            member->program_id,
                            member->expiry,
                            member->episode_num));

        /* UPID filtering */
        if ((user_param->group_request->request_type == MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID) ||
            (user_param->group_request->request_type == MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID_TIME_WINDOW))
        {
            if (user_param->group_request->upid != member->program_id)
            {
                status = MHSI_INT_STATUS_OK;
                break;
            }
        }

        if (user_param->group_request->evt_db_info != NULL)
        {
            for (loop_ctr = 0U; loop_ctr < user_param->group_request->num_db_info; ++loop_ctr)
            {
                if ((member->content_handle >= user_param->group_request->evt_db_info[loop_ctr].key_start) &&
                    (member->content_handle <= user_param->group_request->evt_db_info[loop_ctr].key_end))
                {
                    is_chandle_found = true;
                    break;
                }
            }
            if (is_chandle_found == false)
            {
                MHSI_QC_LOG_INFO1(("c_handle: %u is not present in any of the segments for given time window",
                                  member->content_handle));
                status = MHSI_INT_STATUS_OK;
                break;
            }
        }

        status = MHSI_QC_FetchDB(
                            MHSI_INT_FILE_TYPE_EVENT,
                            &db_slot,
                            &slot_crit,
                            (MHSI_CC_FILE_INFO*)NULL);
        /*
         * It is foreseeable that one, or more, of the future segments
         * may not have been acquired depending on the configuration.
         * But, failure to fetch one such segment need not halt the
         * decoding of the group binxml fragment and hence, the status
         * is reset to MHSI_INT_STATUS_OK.
         */
        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_WARN(("MHSI_QC_FetchDB failed, not necessarily an issue"));
            status = MHSI_INT_STATUS_OK;
            break;
        }

        /*
         * The duration over which the file spans is checked against the bounds
         * of the given time window, if a window is specified.
         */
        if((user_param->group_request->window_start_time) &&
           (user_param->group_request->window_end_time))
        {
            if(!((user_param->group_request->window_end_time >= db_slot->db_mgmt.start_date_time) &&
                 (user_param->group_request->window_start_time <= db_slot->db_mgmt.end_date_time)))
            {
                status = MHSI_INT_STATUS_OK;
                break;
            }
        }

        user_param->episode_num = member->episode_num;

        status = MHSI_QC_LockDBMutex(
                                &(db_slot->db_mutex));
        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        status = MHSI_QC_PrepEventStmtEx(db_slot,
                                      MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_BINXML_BY_CHANDLE);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_PrepEventStmtEx failed: Status=%d",
                               status));
            break;
        }

        db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_binxml_by_c_handle,
                            (int)MHSI_QC_BIND_ELEMENT_1,
                            (int)member->content_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        temp_user_params.group_request = user_param->group_request;
        temp_user_params.num_of_results = &temp_num_of_results;
        temp_user_params.episode_num = user_param->episode_num;

        temp_user_params.res_e_handle = NULL;
        temp_user_params.res_e_handle = (MHSI_QC_COMPLETE_EVENT_REQUEST *)MHSI_QC_MALLOC(
            sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST) * MHSI_QC_CONTENT_MAX_NUM_EVT_HDL);

        if(NULL == temp_user_params.res_e_handle)
        {
            MHSI_QC_LOG_ERROR(("Malloc failed for %d bytes", (sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST) *
                                                              MHSI_QC_CONTENT_MAX_NUM_EVT_HDL)));
        }
        else
        {
            status = MHSI_QC_DB_ExecPrepStmt(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_binxml_by_c_handle,
                                (void*)&temp_user_params,
                                (void*)db_slot,
                                (MHSI_QC_DB_PrepStmtCallBack)
                                        MHSI_QC_GetEHandleUsingCHandleCallback);
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                break;
            }

            /* discard events which do not belong to service bouquet and time window,
             * copy the rest to output structure.
             */
            MHSI_QC_LOG_INFO1(("Found %d handles. Now filter them.",temp_num_of_results));
            if(MHSI_INT_STATUS_OK != MHSI_QC_FilterValidEHandles(db_slot,
                                                                 &temp_user_params,
                                                                 user_param))
            {
                MHSI_QC_LOG_WARN(("MHSI_QC_FilterValidEHandles FAILED"));
            }

            (void)MHSI_QC_FREE(temp_user_params.res_e_handle);
        }

        /* break further binxml decoding */
        if (user_param->group_request->num_of_e_handles <=
            (*user_param->num_of_results))
        {
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
    }while(flag);

    if(db_slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_INFO_USING_C_HANDLE_PARAM* c_han_param = NULL;
    MHSI_QC_GROUP_SCHEMA_FIELDS group;
    MHSI_QC_BINXML_PARAM binxml_param;
    char* binxml_fragment = NULL;
    int32_t results = 0;
    uint32_t i = 0;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    MHSI_QC_EX_GROUP_ID_UPID_USER_PARAM user_param = {0};
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEHandleForGivenGIDUPID");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        *num_of_results = 0u;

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
                           (int)group_request->group_id);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            c_han_param = (MHSI_QC_INFO_USING_C_HANDLE_PARAM*)MHSI_QC_MALLOC(sizeof(MHSI_QC_INFO_USING_C_HANDLE_PARAM));

            if(!c_han_param)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
                break;
            }

            c_han_param->info = NULL;
            c_han_param->info_by_crid = NULL;
            c_han_param->results = &results;
            c_han_param->e_handle = NULL;

            status = MHSI_QC_DB_ExecPrepStmt(
                                         f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
                                         (void*)c_han_param,
                                         &binxml_fragment,
                                         (MHSI_QC_DB_PrepStmtCallBack)
                                                MHSI_QC_GetEventInfoByCRIDCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                break;
            }

            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(f_mhsi_qc_grp_db.db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                if(binxml_fragment != NULL)
                {
                    MHSI_QC_FREE(binxml_fragment);
                    binxml_fragment = NULL;
                }
                break;
            }

            mutex_locked = (bool)false;

            if(binxml_fragment)
            {
                user_param.res_e_handle = res_e_handle;
                user_param.group_request = group_request;
                user_param.num_of_results = (void *)num_of_results;

                group.group_cb = (MHSI_QC_BINXML_GRP_CB)MHSI_QC_GetEHandleUsingCHandle;
                group.user_param = (void*)&user_param;
                group.required_fields = MHSI_QC_GRP_SCHEMA_FIELD_MEMBER;

                binxml_param.tag = NULL;
                binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_GROUP;
                binxml_param.binxml_output.grp_schema_output = &group;

                status = MHSI_QC_DecodeBinXML(
                                    binxml_fragment,
                                    &binxml_param);

                for (i = 0; i < *num_of_results; ++i)
                {
                    res_e_handle[i].cache.season_num = group.season_num;
                }

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
                }

                MHSI_QC_FREE(binxml_fragment);
            }
        }
    }while(flag);

    if(c_han_param)
    {
        MHSI_QC_FREE(c_han_param);
    }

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
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetSeriesInfoByShowIDCallback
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
static MHSI_INT_STATUS MHSI_QC_GetSeriesInfoByShowIDCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    char** fragment = NULL;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetSeriesInfoByShowIDCallback");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT group_expiration, group_type, binxml_fragment
     * FROM Groups WHERE g_handle =:A;
     */

    str_val = str_val;
    argc    = argc;
    p_arg = p_arg;

    fragment = (char**)result;

    *fragment = NULL;

    *fragment = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_2] + 1U);

    if(*fragment)
    {
        memcpy(*fragment,
               str_val[MHSI_QC_RESULT_ELEMENT_2],
               (size_t)str_len[MHSI_QC_RESULT_ELEMENT_2]);

        (*fragment)[str_len[MHSI_QC_RESULT_ELEMENT_2]] = NULL_TERMINATOR;
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}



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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_INT_STATUS temp_status = MHSI_INT_STATUS_OK;
    MHSI_QC_GROUP_SCHEMA_FIELDS group;
    MHSI_QC_BINXML_PARAM binxml_param;
    char* binxml_fragment = NULL;
    bool state_set = (bool)false;
    bool mutex_locked = (bool)false;
    uint32_t count = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetSeriesIDListForGivenShow");
    MHSI_QC_LOG_FN_ENTRY();

    *num_series = 0u;

    if((NULL == series_list) || (NULL == num_series))
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("NULL params passed."));
    }
    else
    {
        status = MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_grp_db.segment_state),
                                    MHSI_QC_SEG_STATE_EXEC,
                                    &(f_mhsi_qc_grp_db.user_count),
                                    &(f_mhsi_qc_grp_db.awaiting_release));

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
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(status == MHSI_INT_STATUS_OK)
        {
            state_set = (bool)true;

            if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                if(f_mhsi_qc_grp_db_initialised)
                {
                    status = MHSI_QC_LockDBMutex(
                                            &(f_mhsi_qc_grp_db.db_mutex));

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                    }
                    else
                    {
                        mutex_locked = (bool)true;
                    }
                }
                else
                {
                    MHSI_QC_LOG_ERROR(("Group DB not yet initialised"));
                    status = MHSI_INT_STATUS_NOT_OK;
                }

                if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }

            if(MHSI_INT_STATUS_OK == status)
            {
                db_status = DBENGINE_API_BindInt(
                               f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
                               (int)MHSI_QC_BIND_ELEMENT_1,
                               (int)show_id);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
                else
                {
                    status = MHSI_QC_DB_ExecPrepStmt(
                                                 f_mhsi_qc_grp_db.stmt_get_grp_info_for_grp_id,
                                                 NULL,
                                                 &binxml_fragment,
                                                 (MHSI_QC_DB_PrepStmtCallBack)
                                                        MHSI_QC_GetSeriesInfoByShowIDCallback);

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                            "err_msg:%s", status,
                                            MHSI_QC_DBErrorMsg(f_mhsi_qc_grp_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    else if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                    &(f_mhsi_qc_grp_db.db_mutex)))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                        status = MHSI_INT_STATUS_NOT_OK;
                        if(binxml_fragment != NULL)
                        {
                            MHSI_QC_FREE(binxml_fragment);
                            binxml_fragment = NULL;
                        }
                    }
                    else
                    {
                        mutex_locked = (bool)false;

                        if(binxml_fragment)
                        {
                            group.group_cb = NULL;
                            group.user_param = NULL;
                            group.required_fields = MHSI_QC_GRP_SCHEMA_FIELD_CHILD_GROUPS;
                            group.child_group_index = MHSI_INT_INVALID_NUMBER;

                            binxml_param.tag = NULL;
                            binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_GROUP;
                            binxml_param.binxml_output.grp_schema_output = &group;

                            status = MHSI_QC_DecodeBinXML(
                                                binxml_fragment,
                                                &binxml_param);

                            if(MHSI_INT_STATUS_OK != status)
                            {
                                MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
                                status = MHSI_INT_STATUS_NOT_OK;
                            }
                            else
                            {
                                if(group.child_group_index >= 0)
                                {
                                    for(count = 0U;count <= (uint32_t)group.child_group_index; count++)
                                    {
                                        /* Store group IDs only if it is of type 'Series' */
                                        if(MHSI_API_GROUP_TYPE_SERIES == group.child_group[count].group_type)
                                        {
                                            MHSI_QC_LOG_INFO1(("Series %u: %u",count,group.child_group[count].handle_ref));
                                            series_list[*num_series] = group.child_group[count].handle_ref;
                                            *num_series = *num_series + 1U;
                                        }
                                    }

                                    if(0U == *num_series)
                                    {
                                        /* No group ID of type 'Series' is present in given Show */
                                        MHSI_QC_LOG_INFO1(("No group of type 'Series' found"));
                                    }
                                }
                                else
                                {
                                    /* No groups are present in given Show */
                                    MHSI_QC_LOG_INFO1(("No groups found"));
                                    *num_series = 0U;
                                }
                            }

                            MHSI_QC_FREE(binxml_fragment);
                            binxml_fragment = NULL;
                        }
                        else
                        {
                            /* Show ID not present in the DB */
                            MHSI_QC_LOG_INFO1(("Invalid Show ID : %u",show_id));
                        }
                    }
                }
            }
        }
        else
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(mutex_locked)
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(f_mhsi_qc_grp_db.db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            temp_status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(state_set)
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_IdleGroupDB())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_IdleGroupDB failed."));
            temp_status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        status = temp_status;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}



