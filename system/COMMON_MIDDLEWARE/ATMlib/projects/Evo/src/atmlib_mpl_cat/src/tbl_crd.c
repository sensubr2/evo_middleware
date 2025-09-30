/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
    recovery data base so it will be called in short CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h" 
#include "string.h"

/* project include files */
#include "tbl_crd.h"
#include "dbengine_api.h"
#include "cdb_utils.h"
#include "fusionsafec.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define MAX_STMT_SIZE    300U

typedef enum _STMT_ID
{
    E_STMT_ID_CREATE_TABLE = 0,
    E_STMT_ID_DROP_TABLE,
    E_STMT_ID_CLEAN_TABLE,
    E_STMT_ID_LAST
} STMT_ID;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char *CampaignRecoveryDataTableStatements[] = {
    "CREATE TABLE  CRD ("
    "CAMPAIGN_ID            INTEGER PRIMARY KEY, "
    "EXPIRATION_DATE        INTEGER, "
    "DELETION_TIME          INTEGER, "
    "DAILY_CAP                INTEGER DEFAULT 0, "
    "HOUSEHOLD_CAP          INTEGER DEFAULT 0 ) ",
    "DROP TABLE CRD",
    "DELETE FROM CRD",
    NULL
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static char StmtArray[E_ATMLIB_MPL_CAT_CLIENT_ID_LAST][MAX_STMT_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************        API functions             ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_CreateTable(ATMLIB_MPL_CAT_CLIENT_ID    client_id)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_CreateTable)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

    if (CDB_UTILS_IsTableExist(client_id, "CRD") == false) 
    {
        status = CDB_UTILS_Exec(client_id, CampaignRecoveryDataTableStatements[E_STMT_ID_CREATE_TABLE]);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    }
    
    ATM_EXIT_POINT
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_DropTable(ATMLIB_MPL_CAT_CLIENT_ID    client_id)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_DropTable)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

    if (CDB_UTILS_IsTableExist(client_id, "CRD") == true) 
    {    
        status = CDB_UTILS_Exec(client_id, CampaignRecoveryDataTableStatements[E_STMT_ID_DROP_TABLE]);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    }

    ATM_EXIT_POINT
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_CleanTable(ATMLIB_MPL_CAT_CLIENT_ID    client_id)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_CleanTable)
    SYSTEM_STATUS status;

    status = CDB_UTILS_Exec(client_id, CampaignRecoveryDataTableStatements[E_STMT_ID_CLEAN_TABLE]);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_InsertRecord(ATMLIB_MPL_CAT_CLIENT_ID client_id,
                                    const CDB_VLIST              *value_list)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_InsertRecord)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    char *stmt = StmtArray[client_id];
    const char *column_name;
    int num_fields =0;
    uint32_t i;
    ATMLIB_MPL_CAT_OBJECT_TYPE dummy;
    errno_t rc;

    ATM_LOG_LOW_REPORT_0("Start");

    rc = strcpy_s(stmt, MAX_STMT_SIZE, "INSERT OR REPLACE INTO CRD (");
    ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

    for(i=1U; i<(E_ATMLIB_MPL_CAT_PROP_CRD_LAST - ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL); i++)
    {    /* add fields names */
        if ((value_list->values_type_array[i] & CDB_VLIST_PROP_TYPE_BIT_MASK) != CDB_VLIST_PROP_TYPE_UNDEF)
        {    /* need to add this field*/
            status = CDB_UTILS_PropIdToColumnName(i + ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL, &column_name, &dummy);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
            rc = strcat_s(stmt, MAX_STMT_SIZE, column_name);
            ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

            rc = strcat_s(stmt, MAX_STMT_SIZE, ",");
            ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

            num_fields++;
        }
    }

    ATM_XERR_CHECK_RAISE(num_fields != 0, status, ATMLIB_MPL_CAT_STATUS_MISSING_DATA);
    stmt[strlen(stmt)-1U] = '\0';
    rc = strcat_s(stmt, MAX_STMT_SIZE, ") VALUES (");
    ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

    for(i=1U; i<(E_ATMLIB_MPL_CAT_PROP_CRD_LAST - ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL); i++)
    {    /* add fields values */
        if ((value_list->values_type_array[i] & CDB_VLIST_PROP_TYPE_BIT_MASK) != CDB_VLIST_PROP_TYPE_UNDEF)
        {    /* need to add this field*/
            sprintf(stmt+strlen(stmt), "%u ,", value_list->values_array[i]);
        }
    }
    stmt[strlen(stmt)-1U] = ')';
    ATM_ASSERT(strlen(stmt) < MAX_STMT_SIZE);

    status = CDB_UTILS_Exec(client_id, stmt);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_EXIT_POINT
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_UpdateRecord(ATMLIB_MPL_CAT_CLIENT_ID    client_id,
                                    const CDB_SELECT_SPEC                *select_spec,
                                    const CDB_VLIST                    *value_list)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_UpdateRecord)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    const char *column_name;
    char *stmt = StmtArray[client_id];
    uint32_t i;
    ATMLIB_MPL_CAT_OBJECT_TYPE dummy;
    errno_t rc;

    rc = strcpy_s(stmt, MAX_STMT_SIZE, "UPDATE CRD SET ");
    ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

    for(i=1U; i<(E_ATMLIB_MPL_CAT_PROP_CRD_LAST - ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL); i++)
    {    /* add fields names */
        if ((value_list->values_type_array[i] & CDB_VLIST_PROP_TYPE_BIT_MASK) != CDB_VLIST_PROP_TYPE_UNDEF)
        {    /* need to add this field*/
            status = CDB_UTILS_PropIdToColumnName(i + ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL, &column_name, &dummy);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            switch((value_list->values_type_array[i] & CDB_VLIST_PROP_OPERAND_BIT_MASK))
            {
                case CDB_VLIST_PROP_OPERAND_NONE:
                    sprintf(stmt+strlen(stmt), "%s = %u,", column_name, value_list->values_array[i]);
                    break;

                case CDB_VLIST_PROP_OPERAND_INCREMENT:
                    sprintf(stmt+strlen(stmt), "%s = %s + %u,", column_name, column_name, value_list->values_array[i]);
                    break;

                case CDB_VLIST_PROP_OPERAND_DECREMENT:
                    sprintf(stmt+strlen(stmt), "%s = %s - %u,", column_name, column_name, value_list->values_array[i]);
                    break;

                default:
                    break;
            }
        }
    }

    stmt[strlen(stmt)-1U] = '\0';
    rc = strcat_s(stmt, MAX_STMT_SIZE, " WHERE");
    ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

    for(i=0U; i<CDB_SSPEC_MAX_PROPS; i++)
    {
        if (select_spec->props_array[i] != E_ATMLIB_MPL_CAT_PROP_UNDEF)
        {    /* need to add this field*/
            status = CDB_UTILS_PropIdToColumnName(select_spec->props_array[i], &column_name, &dummy);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
            switch(select_spec->comparisons_array[i])
            {
                case E_ATMLIB_MPL_CAT_COMPARISON_EQUAL:
                    sprintf(stmt+strlen(stmt), " %s = %u AND ", column_name, select_spec->values_array[i]);
                    break;

                case E_ATMLIB_MPL_CAT_COMPARISON_GREATER:
                    sprintf(stmt+strlen(stmt), " %s > %u AND ", column_name, select_spec->values_array[i]);
                    break;

                case E_ATMLIB_MPL_CAT_COMPARISON_LESS:
                    sprintf(stmt+strlen(stmt), " %s < %u AND ", column_name, select_spec->values_array[i]);
                    break;

                default:
                    break;
            }
        }
    }
    ATM_ASSERT(strlen(stmt) < MAX_STMT_SIZE);
    stmt[strlen(stmt)-5U] = '\0';

    status = CDB_UTILS_Exec(client_id, stmt);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_EXIT_POINT
    return(status);
}


/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_DeleteRecord(ATMLIB_MPL_CAT_CLIENT_ID    client_id,
                                    const CDB_SELECT_SPEC        *select_spec)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_DeleteRecord)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    char *stmt = StmtArray[client_id];
    const char *column_name;
    uint32_t i;
    ATMLIB_MPL_CAT_OBJECT_TYPE dummy;
    errno_t rc;

    ATM_LOG_LOW_REPORT_0("Start");

    rc = strcpy_s(stmt, MAX_STMT_SIZE, "DELETE FROM CRD WHERE");
    ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

    for(i=0U; i<CDB_SSPEC_MAX_PROPS; i++)
    {
        if (select_spec->props_array[i] != E_ATMLIB_MPL_CAT_PROP_UNDEF)
        {    /* need to add this field*/
            status = CDB_UTILS_PropIdToColumnName(select_spec->props_array[i], &column_name, &dummy);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
            switch(select_spec->comparisons_array[i])
            {
                case E_ATMLIB_MPL_CAT_COMPARISON_EQUAL:
                    sprintf(stmt+strlen(stmt), " %s = %u AND ", column_name, select_spec->values_array[i]);
                    break;

                case E_ATMLIB_MPL_CAT_COMPARISON_GREATER:
                    sprintf(stmt+strlen(stmt), " %s > %u AND ", column_name, select_spec->values_array[i]);
                    break;

                case E_ATMLIB_MPL_CAT_COMPARISON_LESS:
                    sprintf(stmt+strlen(stmt), " %s < %u AND ", column_name, select_spec->values_array[i]);
                    break;

                default:
                    break;
            }
        }
    }

    ATM_ASSERT(strlen(stmt) < MAX_STMT_SIZE);
    stmt[strlen(stmt)-5U] = '\0';
    status = CDB_UTILS_Exec(client_id, stmt);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_EXIT_POINT
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_CRD_CountRecords(ATMLIB_MPL_CAT_CLIENT_ID    client_id,
                                    uint32_t                *number_of_rows)
{
    ATM_DEBUG_DEFINE_FUNC(TBL_CRD_CountRecords)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    char *stmt = StmtArray[client_id];
    int val = 0;
    errno_t rc;

    ATM_LOG_LOW_REPORT_0("Start");

    rc = strcpy_s(stmt, MAX_STMT_SIZE, "SELECT COUNT (*) FROM CRD");
    ATM_XERR_CHECK_RAISE(rc == EOK, status, ATMLIB_MPL_CAT_STATUS_ERROR);


    status = CDB_UTILS_ExecOneValue(client_id,stmt,&val);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    *number_of_rows = (uint32_t)val;

    ATM_EXIT_POINT
    return(status);
}

/*****************************************************************************/
/***********************        Private functions        ***********************/
/*****************************************************************************/



