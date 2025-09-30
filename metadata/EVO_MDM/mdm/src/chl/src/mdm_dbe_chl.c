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
*  Task/Module Name     : Channel Logo
*  File Name            : mdm_dbe_chl.c
*  Author               : Sirajbabu S
*  Originated           : 27/11/12
*
*  Description          : This file will have all the functionality of sqlite operation
*                         for channel logo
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
#include "dbengine_api.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_log.h"
#include "mdm_dbe_sqlite.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 */

/*lint -save -e64 -e786 */
static char *f_chl_toc_queries[ ] =
{
    "CREATE TABLE if not exists chl_toc(onid INTEGER,tsid INTEGER,sid INTEGER,image_type INTEGER,download_url TEXT,asset_size INTEGER,"
                                    "status_flags INTEGER,activation_mjd,instance INTEGER,row_id INTEGER,PRIMARY KEY (onid,tsid,sid,image_type));",

    "INSERT OR REPLACE INTO chl_toc(onid,tsid,sid,image_type,download_url,asset_size,status_flags,activation_mjd,instance,row_id)"
                                                                                        "VALUES(:A,:B,:C,:D,:E,:F,:G,:H,:I,:J);",

    "UPDATE chl_toc SET asset_size=:A, status_flags=:B WHERE onid=:C and tsid=:D and sid=:E and image_type=:F;",

    "UPDATE chl_toc SET asset_size=:A,status_flags=:B,download_url=:C,activation_mjd=:D,row_id=:E WHERE onid=:F and tsid=:G and sid=:H and image_type=:I;",

    "UPDATE chl_toc SET status_flags= status_flags | :A WHERE instance=:B;",

    "UPDATE chl_toc SET status_flags= status_flags & :A WHERE instance=:B;",

    "SELECT COUNT(*) FROM chl_toc;",

    "SELECT COUNT(*) FROM chl_toc WHERE ((status_flags & :A)=:A);",

    "SELECT * FROM chl_toc WHERE onid=:A and tsid=:B and sid=:C and image_type=:D;",

    "SELECT * FROM chl_toc WHERE ((status_flags & :A)=:A);",

    "SELECT * FROM chl_toc limit 1 OFFSET :A;",

    "DELETE FROM chl_toc WHERE ((status_flags & :A)=:A);",

    "SELECT MAX(row_id) FROM chl_toc;",

    "DELETE FROM chl_toc;",

    "DROP TABLE chl_toc;",
    
    "DELETE from chl_toc WHERE download_url = :A;",
	
    "UPDATE chl_toc SET status_flags= :A WHERE status_flags= :B;"

};

static char *f_chl_cfg_queries[ ]  =
{
    "CREATE TABLE if not exists chl_cfg( schema_version INTEGER,region_id INTEGER,onid INTEGER,tsid INTEGER,sid INTEGER,"
                                        "instance INTEGER, mime_type TEXT, download_status INTEGER,xml_version INTEGER, PRIMARY KEY (instance));",

    "INSERT OR REPLACE INTO chl_cfg(schema_version ,region_id ,onid, tsid, sid, instance ,mime_type ,download_status ,xml_version )"
                                                                                  "VALUES(:A,:B,:C,:D,:E,:F,:G,:H,:I);",

    "UPDATE chl_cfg SET download_status=:A WHERE instance=:B;",

    "UPDATE chl_cfg SET download_status=:A, xml_version=:B;",

    "SELECT COUNT(*) FROM chl_cfg;",

    "SELECT * FROM chl_cfg limit 1 OFFSET :A;",

    "DELETE FROM chl_cfg WHERE instance=:A;",

    "DELETE FROM chl_cfg WHERE onid=:A and tsid=:B and sid=:C;",

    "DELETE FROM chl_cfg;",

    "DROP TABLE chl_cfg;"
};
/*lint -restore */

int32_t MDM_DBE_Retrive_Callback(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result);

/* CHL structure holding the query statement array and its count*/
static MDM_DBE_SQLITE_INFO f_mdm_chl_dbe_sqlite_info =
{
    MDM_DBE_CLIENT_TYPE_CHL,
    (uint16_t)MDM_DB_CFG_LAST,
    (uint16_t)MDM_DB_LAST,
    0,		/* VOD num queries */
    f_chl_cfg_queries,
    f_chl_toc_queries,
    NULL, 	/* VOD queries */
    MDM_DBE_Retrive_Callback
};

/*****************************************************************************
 *  Function Name : MDM_DBE_CHL_GetData
 *****************************************************************************/
 /*!
 *  \brief          This Function will return the query data structure
 *
 *****************************************************************************/
MDM_DBE_SQLITE_INFO* MDM_DBE_CHL_GetData(void)
{
    MDM_DECLARE_FUNCTION("MDM_DBE_CHL_GetData");
    MDM_LOG_FN_ENTRY();

    return (&f_mdm_chl_dbe_sqlite_info);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Retrive_Callback
 *****************************************************************************/
 /*!
 *  \brief          This Function will be called from sql to fill corresponding record information
 *
 *  \param[in/out] p_arg    : it has corresponding data structure to fill the record information
 *                            from cfg or toc
 *  \param[in]     argc     : total number of data
 *  \param[in]     str_val  : which hold the string data
 *  \param[in]     str_len  : which hold the length of corresponding string data
 *  \param[in]     int_val  : which hold integer value
 *  \param[out]    result   : to fill the result element(optional)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - input param is invalid
 *
 *****************************************************************************/
int32_t MDM_DBE_Retrive_Callback(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    MDM_DBE_RETRIVAL_INFO*  retrive_info = NULL;
    MDM_CHL_CFG_SCHEMA*     config_index;
    MDM_CHL_TOC_SCHEMA*     service_info;
    uint32_t                str_length;
    uint32_t                col_index;
    int32_t                 callback_status = OK;

    MDM_DECLARE_FUNCTION("MDM_DBE_Retrive_Callback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    result = result;

    do
    {
        retrive_info = (MDM_DBE_RETRIVAL_INFO *)p_arg;

        if(MDM_DBE_FILE_TYPE_TOC == retrive_info->db_file_type)
        {
            service_info =  (MDM_CHL_TOC_SCHEMA *)retrive_info->output_data;

            for(col_index = 0; col_index < (uint32_t)argc; col_index++)
            {
                switch(col_index)
                {
                    case MDM_RESULT_ELEMENT_0: /* onid */
                    {
                        service_info->onid = (uint16_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_1: /* tsid */
                    {
                        service_info->tsid = (uint16_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_2: /* sid */
                    {
                        service_info->sid = (uint16_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_3: /* image mask */
                    {
                        service_info->image_type = (uint16_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_4: /* download_url */
                    {
                        service_info->download_url = NULL;

                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            mdm_status = MDM_CTRL_AllocateMemory(
                                            (str_length+1),
                                            (void **)&service_info->download_url);
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_ERROR(("Failed to Allocate a Memory"));
                                break;
                            }
                            memcpy(service_info->download_url, str_val[col_index],str_length);
                            service_info->download_url[str_length]= '\0';
                        }
                    }
                    break;

                    case MDM_RESULT_ELEMENT_5: /* Asset_Size */
                    {
                        service_info->asset_size = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_6:  /* Download Status flag */
                    {
                        service_info->status_flags = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_7: /* activation_data*/
                    {
                        service_info->activation_dateTime = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_8: /* instance */
                    {
                        service_info->instance = (int32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_9: /* instance */
                    {
                        service_info->row_id = (uint32_t)int_val[col_index];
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
            config_index =  (MDM_CHL_CFG_SCHEMA *)retrive_info->output_data;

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
                        config_index->region_id = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_2: /* onid  */
                    {
                        config_index->onid  = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_3: /* tsid  */
                    {
                        config_index->tsid  = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_4: /* sid  */
                    {
                        config_index->sid  = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_5: /* instance  */
                    {
                        config_index->instance = (int32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_6: /* MIME TYPE */
                    {
                        config_index->mime_type = NULL;

                        str_length = (uint32_t)str_len[col_index];
                        if(str_length != 0x00)
                        {
                            mdm_status = MDM_CTRL_AllocateMemory(
                                            (str_length+1),
                                            (void **)&config_index->mime_type);
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_ERROR(("Failed to Allocate a Memory"));
                                break;
                            }
                            memcpy(config_index->mime_type, str_val[col_index],str_length);
                            config_index->mime_type[str_length]= '\0';
                        }
                    }
                    break;

                    case MDM_RESULT_ELEMENT_7: /* Download Status */
                    {
                        config_index->download_status = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MDM_RESULT_ELEMENT_8: /* xml version  */
                    {
                        config_index->xml_version = (uint32_t)int_val[col_index];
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

