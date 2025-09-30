/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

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
#include "tbl_db_ver.h"
#include "dbengine_api.h"
#include "cdb_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define MAX_STATEMENT_SIZE 40U
typedef enum _STMT_ID
{
    E_STMT_ID_CREATE_TABLE = 0,
    E_STMT_ID_DROP_TABLE,
	E_STMT_ID_CLEAN_TABLE,
	E_STMT_ID_INSERT_DUMMY_RECORD,
	E_STMT_ID_SELECT_DB_VERSION,
    E_STMT_ID_LAST
} STMT_ID;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char *DbVerTableStatements[] = {
	"CREATE TABLE  DB_INFO ("
		"VERSION				INTEGER NOT NULL)",
	"DROP TABLE  DB_INFO",
	"DELETE FROM DB_INFO",
	"INSERT INTO DB_INFO (VERSION) VALUES (0)",
	"SELECT VERSION FROM DB_INFO LIMIT 1",
	NULL
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS TBL_DB_VER_CreateTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id)
{
	ATM_DEBUG_DEFINE_FUNC(TBL_DB_VER_CreateTable)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	if (CDB_UTILS_IsTableExist(client_id, "DB_INFO") == false) 
	{
		status = CDB_UTILS_Exec(client_id, DbVerTableStatements[E_STMT_ID_CREATE_TABLE]);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = CDB_UTILS_Exec(client_id, DbVerTableStatements[E_STMT_ID_INSERT_DUMMY_RECORD]);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_DB_VER_DropTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id)
{
	ATM_DEBUG_DEFINE_FUNC(TBL_DB_VER_DropTable)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;

	if (CDB_UTILS_IsTableExist(client_id, "DB_INFO") == true) 
{
		status = CDB_UTILS_Exec(client_id, DbVerTableStatements[E_STMT_ID_DROP_TABLE]);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
}

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_DB_VER_CleanTable(ATMLIB_MPL_CAT_CLIENT_ID	client_id)
{
	ATM_DEBUG_DEFINE_FUNC(TBL_DB_VER_CleanTable)
	SYSTEM_STATUS status;

	status = CDB_UTILS_Exec(client_id, DbVerTableStatements[E_STMT_ID_CLEAN_TABLE]);
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_DB_VER_GetDbVersion(ATMLIB_MPL_CAT_CLIENT_ID client_id,
									  uint32_t				   *db_version)
{
	ATM_DEBUG_DEFINE_FUNC(TBL_DB_VER_GetDbVersion)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	int ver = 0;

	if (CDB_UTILS_IsTableExist(client_id, "DB_INFO") == true) 
	{
		status = CDB_UTILS_ExecOneValue(client_id, 
										DbVerTableStatements[E_STMT_ID_SELECT_DB_VERSION],
										&ver);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}

	*db_version = (uint32_t)ver;
	ATM_LOG_LOW_REPORT_1("DB version is: %d", *db_version);

	ATM_EXIT_POINT
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS TBL_DB_VER_SetDbVersion(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									  uint32_t					db_version)
{
	ATM_DEBUG_DEFINE_FUNC(TBL_DB_VER_DropTable)
	char			stmt[MAX_STATEMENT_SIZE];
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_1("Set DB version to: %d", db_version);
	sprintf(stmt, "UPDATE DB_INFO SET VERSION=%d ", db_version);
	ATM_ASSERT(strlen(stmt) < MAX_STATEMENT_SIZE);
	status = CDB_UTILS_Exec(client_id, stmt);
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	return (status) ;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


