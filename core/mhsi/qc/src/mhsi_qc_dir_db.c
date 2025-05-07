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
*  Task/Module Name            : Directory Database / Query Controller
*  File Name                   : mhsi_qc_dir_db.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 22/04/2010
*
*  Description                 : This source file implements the functionality
*                                to extract the contents from directory
*                                database based on various filters that are
*                                exposed to content controller.
*
******************************************************************************/

/*! @file mhsi_qc_dir_db.c
 *  @brief  Interface defintion of Directory DB for MH.SI.
 */
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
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
#include "apimhsi_search.h"
#include "apimhsi_common_ext.h"
#include "dbengine_api.h"
#include "binxml_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"

#ifdef ENABLE_IBSI_SUPPORT
static char f_mhsi_qc_query_get_dir_db_info[] = "SELECT * FROM Directory WHERE "
                                                "d_char_set == -1;";
static char f_mhsi_qc_query_dir_info_for_lang[] = "SELECT * FROM Directory WHERE "
                                                "d_lang LIKE ?;";
static char f_mhsi_qc_query_get_languages[] = "SELECT DISTINCT d_lang FROM Directory "
                                              "where d_char_set != -1;";
#else
static char f_mhsi_qc_query_get_dir_db_info[] = "SELECT * FROM directory WHERE "
                                                "char_set == -1;";
static char f_mhsi_qc_query_dir_info_for_lang[] = "SELECT * FROM directory WHERE "
                                                "lang LIKE ?;";
static char f_mhsi_qc_query_get_languages[] = "SELECT DISTINCT lang FROM directory "
                                              "where char_set != -1;";
#endif

typedef enum MHSI_QC_QUERY_TYPE_DIR_DB_TAG
{
    MHSI_QC_QUERY_TYPE_UNDEF,
    MHSI_QC_QUERY_TYPE_GET_DIR_DB_INFO,
    MHSI_QC_QUERY_TYPE_GET_DIR_INFO_LANG,
    MHSI_QC_QUERY_TYPE_GET_LANG,
    MHSI_QC_QUERY_TYPE_LASTVALUE
}MHSI_QC_QUERY_TYPE_DIR_DB;

static MHSI_QC_QUERY f_mhsi_qc_query_dir_db[] = {
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_UNDEF,
        NULL
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_DIR_DB_INFO,
        f_mhsi_qc_query_get_dir_db_info
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_DIR_INFO_LANG,
        f_mhsi_qc_query_dir_info_for_lang
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_GET_LANG,
        f_mhsi_qc_query_get_languages
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_LASTVALUE,
        NULL
    }
};

/******************************************************************************
 *  Function Name : MHSI_QC_Dir_Languages_Callback
 *****************************************************************************/
 /*!
 *  @brief          callback function to extract list of languages from
 *                  directory database.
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
static MHSI_INT_STATUS MHSI_QC_Dir_Languages_Callback(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* result)
/******************************************************************************/
{
    int32_t col_index;
    char* lang;
    uint32_t *results = (uint32_t *)result;

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;

    if(p_arg)
    {
        lang = (char*)p_arg;
        lang += ((*results) * 3U); /*
                                    * 3 characters are to be used to
                                    * denote a language.
                                    */


        for(col_index = 0; col_index < argc; col_index++)
        {
            switch(col_index)
            {
                case MHSI_QC_RESULT_ELEMENT_0:
                {
                    /*
                     * 3 characters are to be used
                     * to denote a language.
                     */

                    memcpy(lang,
                           str_val[col_index],
                           (size_t)3);

                }
                break;
                default:
                    break;
            }
        }

        *results += 1U;
    }

    return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_Dir_DB_Callback
 *****************************************************************************/
 /*!
 *  @brief          callback function to extract all the fields from the
 *                  directory database.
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
MHSI_INT_STATUS MHSI_QC_Dir_DB_Callback(
                                    void* p_arg,
                                    int32_t argc,
                                    const char** str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void* result)
/******************************************************************************/
{
    MHSI_QC_DIRECTORY_DB_INFO  record;
    MHSI_QC_DIR_DBINFO_CALLBACK directory_db_callback;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    int32_t col_index;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_Dir_DB_Callback");
    MHSI_QC_LOG_FN_ENTRY();

    p_arg = p_arg;
    str_val = str_val;
    result = result;

    directory_db_callback = p_arg;
    memset(&record, 0, sizeof(MHSI_QC_DIRECTORY_DB_INFO));

    for(col_index = 0; col_index < argc; col_index++)
    {
        switch(col_index)
        {
            case MHSI_QC_RESULT_ELEMENT_0: /* Version */
            {
                record.version = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_1: /* Actual Size */
            {
                record.size = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_2: /* Compressed Size */
            {
                record.compressed_size = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_3:  /* Start Time */
            {
                record.start_date_time = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_4: /* End Time */
            {
                record.end_date_time = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_5:  /* File Name */
            {
                memcpy(record.filename, str_val[col_index], (size_t)str_len[col_index]);
                record.filename[str_len[col_index]] = NULL_TERMINATOR;
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_6:  /* Model ID */
            {
                record.model_id = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_7:  /* Usage */
            {
                record.usage = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_8:  /* Key Start */
            {
                record.key_start = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_9:/* Key End */
            {
                record.key_end = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_10: /* Schema Version */
            {
                record.schema_version = int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_11: /* Lang */
            {
                memcpy(record.lang, str_val[col_index], (size_t)str_len[col_index]);
                record.lang[str_len[col_index]] = NULL_TERMINATOR;
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_12: /* Encoded Character Set */
            {
                record.char_set = int_val[col_index];
            }
            break;

            default:
            {
            }
            break;
        }
    }

    MHSI_QC_LOG_INFO3(("version: %u | size: %u | compressed_size:%u",
                        record.version, record.size, record.compressed_size));

    MHSI_QC_LOG_INFO3(("start_date_time: %u | end_date_time: %u | usage:%u",
                        record.start_date_time, record.end_date_time,
                        record.usage));

    MHSI_QC_LOG_INFO3(("model_id: %u | key_start: %u | key_end:%u",
                        record.model_id, record.key_start,record.key_end));

    MHSI_QC_LOG_INFO3(("schema_version: %u | char_set: %u",
                        record.schema_version, record.char_set));

    MHSI_QC_LOG_INFO3(("filename: %s", record.filename));

    MHSI_QC_LOG_INFO3(("lang: %s", record.lang));

    directory_db_callback(&record);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_IFToCC_GetLanguages
 *****************************************************************************/
 /*!
 *  @brief          This function will retrieve the available languages that
 *                  are present in directory database.
 *
 *  @param[in]      request_criteria - get list of languages from directory db.
 *
 *  @return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_IFToCC_GetLanguages(
                            const MHSI_QC_IFTOCC_DIR_CRITERIA *request_criteria)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    DBENGINE_API_Stmt* dir_db_stmt;
    DBENGINE_API_DbContext* db_handle;
    int32_t results = 0;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_IFToCC_GetLanguages");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!(request_criteria->directory_db_name))
        {
            MHSI_QC_LOG_ERROR(("directory_db_name is NULL."));
            break;
        }

        db_status = DBENGINE_API_Open(
                                request_criteria->directory_db_name,
                                &db_handle);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Open:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Prepare(
                                    db_handle,
                                    f_mhsi_qc_query_dir_db[MHSI_QC_QUERY_TYPE_GET_LANG].query_string,
                                    -1,
                                    &dir_db_stmt,
                                    NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Prepare:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                                        dir_db_stmt,
                                        (void*)request_criteria->element.lang_list->lang_list,
                                        &results,
                                        (MHSI_QC_DB_PrepStmtCallBack)
                                            MHSI_QC_Dir_Languages_Callback);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("MHSI_QC_DB_ExecPrepStmt:status = %d\n"
                             "err_msg: %s\n",status,MHSI_QC_DBErrorMsg(db_handle)));
            break;
        }

        request_criteria->element.lang_list->num_of_languages = (uint8_t)results;

        db_status = DBENGINE_API_Finalize(dir_db_stmt);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Finalize:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Close(db_handle);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Close:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;


}

/*******************************************************************************
 *  Function Name : MHSI_QC_IFToCC_GetDirRecords
 ******************************************************************************/
 /*!
 *  @brief          Function used to retrieve the contents of directory database.
 *
 *  @param[in]      request_criteria - get directory records by language.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_IFToCC_GetDirRecords(
                            const MHSI_QC_IFTOCC_DIR_CRITERIA *request_criteria)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    DBENGINE_API_DbContext* db_handle;
    DBENGINE_API_Stmt* dir_db_stmt;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_IFToCC_GetDirRecords");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!(request_criteria->directory_db_name))
        {
            MHSI_QC_LOG_ERROR(("directory_db_name and/or directory_db_callback"
                             "are/is Null."));
            break;
        }

        db_status = DBENGINE_API_Open(
                                request_criteria->directory_db_name,
                                &db_handle);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Open:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if(request_criteria->element.language)
        {
            db_status = DBENGINE_API_Prepare(
                                        db_handle,
                                        f_mhsi_qc_query_dir_db[MHSI_QC_QUERY_TYPE_GET_DIR_INFO_LANG].query_string,
                                        -1,
                                        &dir_db_stmt,
                                        NULL);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("DBENGINE_API_Prepare:status = %d\n"
                                 "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            db_status = (uint32_t)DBENGINE_API_BindText(
                                        dir_db_stmt,
                                        (int32_t)MHSI_QC_BIND_ELEMENT_1,
                                        request_criteria->element.language,
                                        -1);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        else
        {
            db_status = (uint32_t)DBENGINE_API_Prepare(
                                        db_handle,
                                        f_mhsi_qc_query_dir_db[MHSI_QC_QUERY_TYPE_GET_DIR_DB_INFO].query_string,
                                        -1,
                                        &dir_db_stmt,
                                        NULL);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("DBMGR_PrepareStmt:status = %d\n"
                                 "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                                        dir_db_stmt,
                                        (MHSI_QC_DIR_DBINFO_CALLBACK)
                                            request_criteria->directory_db_callback,
                                        NULL,
                                        (MHSI_QC_DB_PrepStmtCallBack)
                                            MHSI_QC_Dir_DB_Callback);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("MHSI_QC_DB_ExecPrepStmt:status = %d\n"
                             "err_msg: %s\n",status,MHSI_QC_DBErrorMsg(db_handle)));
            break;
        }

        db_status = DBENGINE_API_Finalize(dir_db_stmt);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Finalize:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Close(db_handle);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Close:status = %d\n"
                             "err_msg: %s\n",db_status,MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}


