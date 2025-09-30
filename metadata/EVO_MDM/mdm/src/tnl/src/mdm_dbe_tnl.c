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
*  Task/Module Name     : TNL Db-engine
*  File Name            : mdm_dbe_tnl.c
*  Author               : Pooja S
*  Originated           : 14/3/13
*
*  Description          : This file will have all the functionality of sqlite operation
*                         for tnl
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemalarm.h"

#include "systemlocator.h"
#include "diag_log.h"

#include "apimdm.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_log.h"
/* lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 */

/*lint -save -e64 -e786 */

static char *f_tnl_toc_queries[ ] =
{
    "CREATE TABLE if not exists Thumbnail(download_url TEXT,hash_key UNSIGNED INTEGER, asset_size INTEGER,status_flags INTEGER,"
                                "access_time INTEGER,download_time INTEGER,incremental_val INTEGER, PRIMARY KEY (hash_key));",

    "INSERT OR REPLACE INTO Thumbnail(download_url ,hash_key,asset_size ,status_flags,access_time,download_time,incremental_val)"
                                "VALUES(:A,:B,:C,:D,:E,:F,:G);",

    "UPDATE Thumbnail SET asset_size= :A, status_flags= :B,access_time= :C,download_time=:D where hash_key= :E;",

    "UPDATE Thumbnail SET status_flags= status_flags | :A;",

    "SELECT COUNT(*) from Thumbnail WHERE ((status_flags & :A)=:A);",

    "SELECT COUNT(*) from Thumbnail;",

    "SELECT * from Thumbnail WHERE hash_key= :A;",

    "SELECT * from Thumbnail WHERE ((status_flags & :A)=:A);",

    "SELECT * from Thumbnail limit 1 OFFSET :A;",

    "DELETE from Thumbnail WHERE ((status_flags & :A)=:A);",

    "SELECT * FROM Thumbnail WHERE incremental_val = (SELECT MAX(incremental_val) FROM Thumbnail);",

    "SELECT * FROM Thumbnail ORDER BY download_time DESC limit 1;",

    "UPDATE Thumbnail SET status_flags= status_flags & :A;",

    "UPDATE Thumbnail SET status_flags = :A WHERE hash_key = :B;",

    "DELETE from Thumbnail WHERE download_url = :A;",

    "UPDATE Thumbnail SET status_flags = :A WHERE status_flags = :B ;"
};

static char *f_tnl_cfg_queries[ ]  =
{
    "CREATE TABLE if not exists ThumbnailConfig( schema_version INTEGER,region_id TEXT, catalogue_id TEXT, bouquet_id TEXT, \
                                                              version TEXT, download_status INTEGER,toc_version INTEGER);",

    "INSERT OR REPLACE INTO ThumbnailConfig(schema_version ,region_id ,catalogue_id ,bouquet_id, version ,download_status,toc_version)\
                                                                                              VALUES(:A,:B,:C,:D,:E,:F,:G);",

    "UPDATE ThumbnailConfig SET schema_version= :A, region_id= :B,catalogue_id= :C, bouquet_id= :D, version= :E, download_status= :F, toc_version= :G;",

    "SELECT COUNT(*) from ThumbnailConfig;",

    "SELECT * from Thumbnailconfig;",

    "DELETE from ThumbnailConfig;",
};
/*lint -restore */

int32_t MDM_TNL_DBE_Retrive_Callback(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result);

/* TNL structure holding the query statement array and its count*/
static MDM_DBE_SQLITE_INFO f_mdm_tnl_dbe_sqlite_info =
{
    MDM_DBE_CLIENT_TYPE_TNL,
    (uint16_t)MDM_DB_TNL_CFG_LAST,
    (uint16_t)MDM_DB_TNL_LAST,
    0,		/* VOD num queries */
    f_tnl_cfg_queries,
    f_tnl_toc_queries,
    NULL,	/* VOD queries */
    MDM_TNL_DBE_Retrive_Callback
};

/*****************************************************************************
 *  Function Name : MDM_DBE_TNL_GetData
 *****************************************************************************/
 /*!
 *  \brief          This Function will return the query data structure
 *
 *****************************************************************************/
MDM_DBE_SQLITE_INFO* MDM_DBE_TNL_GetData(void)
{
    MDM_DECLARE_FUNCTION("MDM_DBE_TNL_GetData");
    MDM_LOG_FN_ENTRY();

    return (&f_mdm_tnl_dbe_sqlite_info);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_DBE_Retrive_Callback
 *****************************************************************************/
 /*!
 *  \brief          This Function will be called from sql to fill corresponding record information
 *
 *  \param[in/out] p_arg    : it has corresponding data structure to fill the record information
 *                            from cfg or toc
 *
 *  \param[in]     argc     : total number of data
 *
 *  \param[in]     str_val  : which hold the string data
 *
 *  \param[in]     str_len  : which hold the length of corresponding string data
 *
 *  \param[in]     int_val  : which hold integer value
 *
 *  \param[out]    result   : to fill the result element(optional)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - input param is invalid
 *
 *****************************************************************************/
int32_t MDM_TNL_DBE_Retrive_Callback(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    MDM_DBE_RETRIVAL_INFO*  retrive_info = NULL;
    MDM_TNL_CFG_SCHEMA*     config_index;
    MDM_TNL_TOC_SCHEMA*     tnl_data;
    uint32_t                str_length;
    uint32_t                col_index;
    int32_t                 callback_status = OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_DBE_Retrive_Callback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    result = result;

    do
    {
        retrive_info = (MDM_DBE_RETRIVAL_INFO *)p_arg;

        if(MDM_DBE_FILE_TYPE_TOC == retrive_info->db_file_type)
        {
            tnl_data =  (MDM_TNL_TOC_SCHEMA *)retrive_info->output_data;

            for(col_index = 0; col_index < (uint32_t)argc; col_index++)
            {
                switch(col_index)
                {
                    case MDM_RESULT_ELEMENT_0: /* url */
                    {
                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            mdm_status = MDM_CTRL_AllocateMemory(
                                            (str_length+1),
                                            (void **)&tnl_data->download_url);
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_ERROR(("Failed to Allocate a Memory for TNL URL"));
                                break;
                            }
                            memcpy(tnl_data->download_url, str_val[col_index],str_length);
                            tnl_data->download_url[str_length]= '\0';
                        }
                    }
                    break;

                    case MDM_RESULT_ELEMENT_1: /* hash key */
                    {
                        tnl_data->hash_key = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_2: /* size */
                    {
                        tnl_data->asset_size = (uint32_t)int_val[col_index];;
                    }
                    break;

                    case MDM_RESULT_ELEMENT_3: /* Download Status flag */
                    {
                        tnl_data->status_flags = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_4:  /* Access Time */
                    {
                        tnl_data->access_time = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_5: /* Download time */
                    {
                        tnl_data->download_time = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_6:  /* unique row id */
                    {
                        tnl_data->unique_row_id = (uint32_t)int_val[col_index];
                    }
                    break;

                    default:
                    {
                    }
                    break;
                }
            }
        }
        else if(MDM_DBE_FILE_TYPE_CFG == retrive_info->db_file_type)
        {
            config_index =  (MDM_TNL_CFG_SCHEMA *)retrive_info->output_data;

            for(col_index = 0; col_index < (uint32_t)argc; col_index++)
            {
                switch(col_index)
                {
                    case MDM_RESULT_ELEMENT_0: /* schema_version */
                    {
                        config_index->schema_version = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_1: /* region_id  */
                    {
                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            strcpy((char *)config_index->region_id,(char *)str_val[col_index]);
                        }
                    }
                    break;

                    case MDM_RESULT_ELEMENT_2: /* catalogue id  */
                    {
                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            strcpy((char *)config_index->catalogue_id,(char *)str_val[col_index]);
                        }                    
                    }
                    break;
                    
                    case MDM_RESULT_ELEMENT_3: /* bouquet_id  */
                    {
                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            strcpy((char *)config_index->bouquet_id,(char *)str_val[col_index]);
                        }                    
                    }
                    break;

                    case MDM_RESULT_ELEMENT_4: /* version  */
                    {
                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            strcpy((char *)config_index->version,(char *)str_val[col_index]);
                        }
                    }
                    break;

                    case MDM_RESULT_ELEMENT_5: /* Download Status */
                    {
                        config_index->download_status = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_6: /* toc version */
                    {
                        config_index->toc_version = (uint32_t)int_val[col_index];
                    }
                    break;

                    default:
                    {
                    }
                    break;
                }
            }
        }
        else
        {
            MDM_LOG_ERROR(("Invalid DB Name"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    } while(false);

    if(MDM_INT_STATUS_NOT_OK == mdm_status)
    {
        callback_status = NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (callback_status);
}


