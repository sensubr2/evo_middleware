/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or  issued  to any third party.
******************************************************************************
*
*  Project Name         : Evolution CDVR Metadata
*  Task/Module Name     : CDVR
*  File Name            : cdvr_notification_hdl_db.c
*  Author               : Dilip K
*  Originated           : 14/04/2015
*
*  Description          : Implementation of CDVR notification handles Table
*                         interfaces.
******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <semaphore.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"

/* CMCF Includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "deviceman.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* Service includes */
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "pvr_internal.h"
#include "event_db.h"

#include "dp_db_planner.h"
#include "pvr_access.h"
#include "pvr_cfg.h"
#include "dp_xtvutil.h"
#include "pvr_db.h"
#include "pvr_init.h"
#include "pvr_log.h"
#include "db_client_internal.h"
#include "db_client_api.h"
#include "pvr_util.h"
#include "cdvr_notification_hdl_tb.h"

#define CDVR_NH_TABLE_NAME                        "cdvr_nh_tb"   /* Name of CDVR notification handles table */
#define CDVR_NH_TB_INVALID_NUM_PROPERTIES         0              /* Invalid number of notification handle table properties */
#define CDVR_NH_TB_INVALID_STRING_PROP_LENGTH     0              /* Invalid length of NH table string property */

/* CDVR Notification handles Table field Names */
#define CDVR_NH_TB_FIELD_HASH_KEY                "hashKey"          /* CDVR NH table field name for Hash key */
#define CDVR_NH_TB_FIELD_NOTIFICATION_HDL        "notificationHdl"  /* CDVR NH table field name for Notification handle */
#define CDVR_NH_TB_FIELD_PROGRAM_ID              "progID"           /* CDVR NH table field name for Program ID */

#define CDVR_NH_TB_GET_ELEMENT_BY_HASH_KEY_BIND      (1)    /* CDVR NH table bind value for get element by Hash key statement */
#define CDVR_NH_TB_DELETE_ELEMENTS_BY_PROG_ID_BIND   (1)    /* CDVR NH table bind value for delete elements by Program ID statement */

/* CDVR NH table bind values for insert statement */
typedef enum CDVR_NH_TB_INSERT_BIND_
{
    CDVR_NH_TB_INSERT_BIND_HASH_KEY = 1,            /* CDVR NH table insert bind value of Hash key */
    CDVR_NH_TB_INSERT_BIND_NOTIFICATION_HDL,        /* CDVR NH table insert bind value of Notification handle */
    CDVR_NH_TB_INSERT_BIND_PROGRAM_ID,              /* CDVR NH table insert bind value of Program ID */
    CDVR_NH_TB_INSERT_BIND_LAST                     /* Last bind value of CDVR NH table insertion statement */
} CDVR_NH_TB_INSERT_BIND;

/* Property indices of CDVR notification handle table get element statement */
typedef enum _cdvr_nh_tb_get_element_stmt_prop_index_
{
    CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_INVALID = -1,     /* Invalid property index of CDVR NH Table Get element statement */
    CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_HASH_KEY,         /* Property index for Hash key of CDVR NH Table Get element statement */
    CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_NOTIFICATION_HDL, /* Property index for Notification handle of CDVR NH Table Get element statement */
    CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_PROGRAM_ID,       /* Property index for Program ID of CDVR NH Table Get element statement */
    CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_MAX               /* Maximum property index of CDVR NH Table Get element statement */
} CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX;

#define CDVR_NH_TB_STMT_CREATE_TABLE \
                    "CREATE TABLE IF NOT EXISTS "CDVR_NH_TABLE_NAME" (" \
                    CDVR_NH_TB_FIELD_HASH_KEY" INTEGER PRIMARY KEY," \
                    CDVR_NH_TB_FIELD_NOTIFICATION_HDL" TEXT,"\
                    CDVR_NH_TB_FIELD_PROGRAM_ID" INTEGER"\
                    ");"                                    /* SQL Table creation statement of CDVR NH table */

#define  CDVR_NH_TB_SQL_STMT_INSERT \
                    "INSERT INTO "CDVR_NH_TABLE_NAME" (" \
                    CDVR_NH_TB_FIELD_HASH_KEY"," \
                    CDVR_NH_TB_FIELD_NOTIFICATION_HDL"," \
                    CDVR_NH_TB_FIELD_PROGRAM_ID \
                    ") VALUES (" \
                    "?,?,?" \
                    ");"                                    /* SQL Element insertion statement of CDVR NH table */

#define  CDVR_NH_TB_SQL_STMT_GET_ELEMENT_BY_HASH_KEY \
                    "SELECT * FROM "CDVR_NH_TABLE_NAME" WHERE " \
                    CDVR_NH_TB_FIELD_HASH_KEY"=?;"          /* SQL Get element by hash key statement of CDVR NH table */

#define  CDVR_NH_TB_SQL_STMT_DELETE_ELEMENTS_BY_PROG_ID \
                    "DELETE FROM "CDVR_NH_TABLE_NAME" WHERE " \
                    CDVR_NH_TB_FIELD_PROGRAM_ID"=?;"        /* SQL delete elements by program id statement of CDVR NH table */

/* structure for storing notification handle table information */
typedef struct _CDVR_NH_TB_INFO_
{
    BOOLEAN         is_initialized;                         /* Flag to indicate whether table is created or not. */
    sqlite3_stmt    *insert_prep_stmt_handle;               /* Prepare statement for inserting element into table. */
    sqlite3_stmt    *get_element_prep_stmt_handle;          /* Prepare statement for getting element based on hash key. */
    sqlite3_stmt    *delete_elements_prep_stmt_handle;      /* Prepare statement for deleting elements based on program id. */
} CDVR_NH_TB_INFO;

static CDVR_NH_TB_INFO f_cdvr_nh_tb_info = {FALSE,NULL,NULL,NULL};

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_CreateTable
******************************************************************************/
/*!
*  \brief         This function will create table and prepare statements for
*                 insertion, deletion and fetch.
*
*  \param         None
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to create
*                 DP_API_STATUS_OK      - Created successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_CreateTable(void)
{
    int             sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    sqlite3         *pvrdb_handle = NULL;

    PVR_DECLARE_FUNCTION(("DBP_CDVR_NH_TB_CreateTable"));
    PVR_LOG_FN_ENTRY();

    pvrdb_handle = PVRDB_GetDBHandle(DBP_GetCurrentSystemMode());

    if (NULL == pvrdb_handle)
    {
        PVR_LOG_ERROR(("Failed to get PVR DB handle"));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(pvrdb_handle,
            CDVR_NH_TB_STMT_CREATE_TABLE, NULL, NULL, NULL)))
    {
        PVR_LOG_ERROR(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
            CDVR_NH_TB_STMT_CREATE_TABLE, sqlite_status,
            sqlite3_errmsg(pvrdb_handle)));
    }
    else
    {
        PVR_LOG_INFO1(("Table[%s] created", CDVR_NH_TB_STMT_CREATE_TABLE));

        /* Preparing Statement for Insert */
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                    pvrdb_handle, CDVR_NH_TB_SQL_STMT_INSERT, -1,
                                    &(f_cdvr_nh_tb_info.insert_prep_stmt_handle),
                                    NULL)))
        {
            PVR_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                        CDVR_NH_TB_SQL_STMT_INSERT, sqlite_status,
                        sqlite3_errmsg(pvrdb_handle)));
        }
        /* Preparing Statement for Get element by Hash key */
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                    pvrdb_handle, CDVR_NH_TB_SQL_STMT_GET_ELEMENT_BY_HASH_KEY, -1,
                                    &(f_cdvr_nh_tb_info.get_element_prep_stmt_handle),
                                    NULL)))
        {
            PVR_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                        CDVR_NH_TB_SQL_STMT_GET_ELEMENT_BY_HASH_KEY, sqlite_status,
                        sqlite3_errmsg(pvrdb_handle)));
        }
        /* Preparing Statement for delete element by Program ID */
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                    pvrdb_handle, CDVR_NH_TB_SQL_STMT_DELETE_ELEMENTS_BY_PROG_ID, -1,
                                    &(f_cdvr_nh_tb_info.delete_elements_prep_stmt_handle),
                                    NULL)))
        {
            PVR_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                        CDVR_NH_TB_SQL_STMT_DELETE_ELEMENTS_BY_PROG_ID, sqlite_status,
                        sqlite3_errmsg(pvrdb_handle)));
        }
        else
        {
            PVR_LOG_INFO1(("Created table and prepared statements successfully"));
            f_cdvr_nh_tb_info.is_initialized = TRUE;
            return_status = DP_API_STATUS_OK;
        }
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_InsertElement
******************************************************************************/
/*!
*  \brief         This function will insert element into notification handle
*                 table with provided properties.
*
*  \param         [in]tb_element    - Table element to be inserted
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to insert
*                 DP_API_STATUS_OK      - Inserted successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_InsertElement(DBP_CDVR_NH_TB_ELEMENT  *tb_element)
{
    DBP_CDVR_NH_TB_PROPERTY_VALUE   *p_prop_value = NULL;
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    int                             sqlite_status = SQLITE_ERROR;
    ULONG                           prop_indx = 0;
    BOOLEAN                         access_acquired = FALSE;
    sqlite3_stmt                    *insert_elem_stmt = f_cdvr_nh_tb_info.insert_prep_stmt_handle;

    PVR_DECLARE_FUNCTION(("DBP_CDVR_NH_TB_InsertElement"));
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((FALSE == f_cdvr_nh_tb_info.is_initialized) ||
            (NULL == insert_elem_stmt))
        {
            PVR_LOG_ERROR(("CDVR NH TB is uninitialized"));
            break;
        }

        if ((NULL == tb_element) ||
            (CDVR_NH_TB_INVALID_NUM_PROPERTIES == tb_element->num_of_properties) ||
            (NULL == tb_element->element_property))
        {
            PVR_LOG_ERROR(("Invalid parameter(s) for insertion"));
            break;
        }

        return_status = PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        if (DP_API_STATUS_OK != return_status)
        {
            PVR_LOG_ERROR(("Failed to get write access"));
            break;
        }
        access_acquired = TRUE;

        (void)DP_SQLITE3_RESET(insert_elem_stmt);
        (void)DP_SQLITE3_CLEAR_BINDINGS(insert_elem_stmt);

        for (prop_indx = 0; prop_indx < tb_element->num_of_properties; prop_indx++)
        {
            sqlite_status = SQLITE_ERROR;
            p_prop_value = &(tb_element->element_property[prop_indx].property_value);

            switch (tb_element->element_property[prop_indx].property_id)
            {
                case DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY:
                    sqlite_status = sqlite3_bind_int(insert_elem_stmt,
                                                     CDVR_NH_TB_INSERT_BIND_HASH_KEY,
                                                     (int)p_prop_value->integer_value);
                    break;

                case DBP_CDVR_NH_TB_PROPERTY_ID_NOTIFICATION_HANDLE:
                    if ((NULL != p_prop_value->str_value.char_value) ||
                        (CDVR_NH_TB_INVALID_STRING_PROP_LENGTH != p_prop_value->str_value.length))
                    {
                        sqlite_status = sqlite3_bind_text(insert_elem_stmt,
                                                          CDVR_NH_TB_INSERT_BIND_NOTIFICATION_HDL,
                                                          (char *)p_prop_value->str_value.char_value,
                                                          (int)p_prop_value->str_value.length,
                                                          SQLITE_TRANSIENT);
                    }
                    break;

                case DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID:
                    sqlite_status = sqlite3_bind_int(insert_elem_stmt,
                                                     CDVR_NH_TB_INSERT_BIND_PROGRAM_ID,
                                                     (int)p_prop_value->integer_value);
                    break;

                default:
                    break;
            }

            if (SQLITE_OK != sqlite_status)
            {
                PVR_LOG_ERROR(("Binding failed for property_id %lu status 0x%x",
                                                        tb_element->element_property[prop_indx].property_id,
                                                        sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }

        if (DP_API_STATUS_OK != return_status)
        {
            PVR_LOG_ERROR(("Failed to bind values"));
            break;
        }

        sqlite_status = sqlite3_step(insert_elem_stmt);

        if (SQLITE_CONSTRAINT == sqlite_status)
        {
            PVR_LOG_WARN(("sqlite3_step(stmt handle: 0x%08X) return 'SQLITE_CONSTRAINT'",
                                                    insert_elem_stmt));
            return_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (SQLITE_DONE != sqlite_status)
        {
            return_status = DP_API_STATUS_NOT_OK;
        }
    }while(FALSE);

    if (TRUE == access_acquired)
    {
        (void)PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_DeleteElement
******************************************************************************/
/*!
*  \brief         This function will delete elements matching element property
*                 information. Deletion based on program id property is
*                 only supported.
*
*  \param         [in]element_property    - Elements property info of CDVR NH table.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to delete
*                 DP_API_STATUS_OK      - Deleted successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_DeleteElement(DBP_CDVR_NH_TB_PROPERTY  *element_property)
{
    SYSTEM_STATUS               return_status = DP_API_STATUS_NOT_OK;
    int                         sqlite_status = SQLITE_ERROR;
    BOOLEAN                     access_acquired = FALSE;
    sqlite3_stmt                *delete_stmt = f_cdvr_nh_tb_info.delete_elements_prep_stmt_handle;

    PVR_DECLARE_FUNCTION(("DBP_CDVR_NH_TB_DeleteElement"));
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((FALSE == f_cdvr_nh_tb_info.is_initialized) ||
            (NULL == delete_stmt))
        {
            PVR_LOG_ERROR(("CDVR NH TB is uninitialized"));
            break;
        }

        if (NULL == element_property)
        {
            PVR_LOG_ERROR(("Invalid parameter for deleting elements"));
            break;
        }

        if (DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID != element_property->property_id)
        {
            PVR_LOG_ERROR(("deleting element by prop id [%lu] is not supported", element_property->property_id));
            return_status = DP_API_STATUS_NOT_SUPPORTED;
            break;
        }

        return_status = PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE);

        if (DP_API_STATUS_OK != return_status)
        {
            PVR_LOG_ERROR(("Failed to get delete access"));
            break;
        }

        access_acquired = TRUE;

        (void)DP_SQLITE3_RESET(delete_stmt);
        (void)DP_SQLITE3_CLEAR_BINDINGS(delete_stmt);

        sqlite_status = sqlite3_bind_int(delete_stmt,
                                         CDVR_NH_TB_DELETE_ELEMENTS_BY_PROG_ID_BIND,
                                         (int)element_property->property_value.integer_value);

        sqlite_status = sqlite3_step(delete_stmt);

        if (SQLITE_CONSTRAINT == sqlite_status)
        {
            PVR_LOG_WARN(("sqlite3_step(stmt handle: 0x%08X) return 'SQLITE_CONSTRAINT'",
                                                    delete_stmt));
            return_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (SQLITE_DONE != sqlite_status)
        {
            PVR_LOG_FATAL(("sqlite3_step(stmt handle: 0x%08X) failed with 0x%08X",
                                            delete_stmt,
                                            sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }while(FALSE);

    if (TRUE == access_acquired)
    {
        (void)PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DBP_CDVR_NH_TB_GetElement
******************************************************************************/
/*!
*  \brief         This function will fetch element matching element property
*                 information. Fetching based on hash key property is
*                 only supported.
*
*  \param         [in]element_property    - Elements property info of CDVR NH table.
*                 [in]tb_element    - Table element information to be fetched.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to fetch
*                 DP_API_STATUS_OK      - Fetched successfully.
******************************************************************************/
SYSTEM_STATUS DBP_CDVR_NH_TB_GetElement(DBP_CDVR_NH_TB_PROPERTY  *element_property,
                                    DBP_CDVR_NH_TB_ELEMENT   *tb_element)
{
    DBP_CDVR_NH_TB_PROPERTY_VALUE   *p_prop_value = NULL;
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    int                             sqlite_status = SQLITE_ERROR;
    ULONG                           prop_indx = 0;
    BOOLEAN                         access_acquired = FALSE;
    int                             string_length = 0;
    unsigned char                   *p_string_value = NULL;
    sqlite3_stmt                    *get_elem_stmt = f_cdvr_nh_tb_info.get_element_prep_stmt_handle;

    PVR_DECLARE_FUNCTION(("DBP_CDVR_NH_TB_GetElement"));
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((FALSE == f_cdvr_nh_tb_info.is_initialized) ||
            (NULL == get_elem_stmt))
        {
            PVR_LOG_ERROR(("CDVR NH TB is uninitialized"));
            break;
        }

        if (NULL == element_property)
        {
            PVR_LOG_ERROR(("Invalid parameter(s) for fetching element"));
            break;
        }

        if (DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY != element_property->property_id)
        {
            PVR_LOG_ERROR(("fetching element by prop id [%lu] is not supported", element_property->property_id));
            return_status = DP_API_STATUS_NOT_SUPPORTED;
            break;
        }

        if ((NULL == tb_element) ||
            (CDVR_NH_TB_INVALID_NUM_PROPERTIES == tb_element->num_of_properties) ||
            (NULL == tb_element->element_property))
        {
            PVR_LOG_ERROR(("Invalid output parameter(s) for fetching element"));
            break;
        }

        return_status = PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

        if (DP_API_STATUS_OK != return_status)
        {
            PVR_LOG_ERROR(("Failed to get read access"));
            break;
        }

        access_acquired = TRUE;

        (void)DP_SQLITE3_RESET(get_elem_stmt);
        (void)DP_SQLITE3_CLEAR_BINDINGS(get_elem_stmt);

        sqlite_status = sqlite3_bind_int(get_elem_stmt,
                                         CDVR_NH_TB_GET_ELEMENT_BY_HASH_KEY_BIND,
                                         (int)element_property->property_value.integer_value);

        sqlite_status = sqlite3_step(get_elem_stmt);

        if (SQLITE_CONSTRAINT == sqlite_status)
        {
            PVR_LOG_WARN(("sqlite3_step(stmt handle: 0x%08X) return 'SQLITE_CONSTRAINT'",
                                                    get_elem_stmt));
            return_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((SQLITE_DONE != sqlite_status) && (SQLITE_ROW != sqlite_status))
        {
            PVR_LOG_FATAL(("sqlite3_step(stmt handle: 0x%08X) failed with 0x%08X",
                                            get_elem_stmt,
                                            sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        for (prop_indx = 0; prop_indx < tb_element->num_of_properties; prop_indx++)
        {
            p_prop_value = &(tb_element->element_property[prop_indx].property_value);

            switch (tb_element->element_property[prop_indx].property_id)
            {
                case DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY:
                    p_prop_value->integer_value = sqlite3_column_int(get_elem_stmt,
                                                            CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_HASH_KEY);
                    break;

                case DBP_CDVR_NH_TB_PROPERTY_ID_NOTIFICATION_HANDLE:
                    if ((NULL != p_prop_value->str_value.char_value) ||
                        (CDVR_NH_TB_INVALID_STRING_PROP_LENGTH != p_prop_value->str_value.length))
                    {
                        p_string_value = (unsigned char *)sqlite3_column_text(get_elem_stmt,
                                                                     CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_NOTIFICATION_HDL);

                        if (NULL != p_string_value)
                        {
                            string_length = sqlite3_column_bytes(get_elem_stmt,
                                                        CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_NOTIFICATION_HDL);

                            if (string_length > p_prop_value->str_value.length)
                            {
                                string_length = p_prop_value->str_value.length;
                            }

                            memcpy((void *)p_prop_value->str_value.char_value,
                                        (const void *)p_string_value, string_length);
                        }
                        p_prop_value->str_value.char_value[string_length] = '\0';
                    }
                    break;

                case DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID:
                    p_prop_value->integer_value = sqlite3_column_int(get_elem_stmt,
                                                                CDVR_NH_TB_GET_ELEMENT_STMT_PROP_INDEX_PROGRAM_ID);
                    break;

                default:
                    break;
            }
        }
    }while(FALSE);

    if (TRUE == access_acquired)
    {
        (void)PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

