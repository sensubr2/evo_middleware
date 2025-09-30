/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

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
#include "stdlib.h"

/* project include files */
#include "cdb_common.h"
#include "cdb_utils.h"
#include "semaphore.h"
#include "atmlib_mpl_disk_man.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char *CampColumnsNames[] = {
	"CAMPAIGN_ID",
	"VERSION",
	"TYPE",
	"ROTATION_METHOD",
	"START_TIME",
	"END_TIME",
	"MAX_IMPRESSIONS",
	"NUM_USED_IMPRESSIONS",
	"LAST_IMPRESSION_DATE",
	"LAST_PLAYED_AD_ID",
	"SPACING",
	"FREQUENCY_CAP",
	"NUM_SHOWN_IMPRESSIONS_IN_CAP",
	"IS_OBSOLETE",
    "OPERATOR_SIGNALING",
    "PROMO_ID",
    "IS_COPY_ROTATION_CAMPAIGN",
    "LAST_PLAYED_AD_ORDER",
    NULL
};

static const char *AdsColumnsNames[] = {
	"CAMPAIGN_ID",
	"AD_ID",
	"AD_ORDER",
	"MAX_IMPRESSIONS",
	"NUM_USED_IMPRESSIONS",
	"START_DATE",
	"IS_OBSOLETE",
	"END_DATE_TIME",
	"ROTATION_METHOD",
	"ENFORCE_ALL_COPY",
	NULL
};

static const char *InstColumnsNames[] = {
	"AD_INSTANCE_ID",
	"ENCODING_PROFILE",
	"REFERENCE_COUNT",
	"IN_USE_COUNT",
	"AVAIL_STAT",
	"IS_NEW",
	NULL
};

static const char *CaiColumnsNames[] = {
	"CAMPAIGN_ID",
	"AD_ID",
	"AD_INSTANCE_ID",
	"IS_OBSOLETE",
	NULL
};

static const char *CrdColumnsNames[] = {
	"CAMPAIGN_ID",
	"EXPIRATION_DATE",
	"DELETION_TIME",
	"DAILY_CAP",
	"HOUSEHOLD_CAP",
	NULL
};


/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern sem_t g_DbengineSem;
extern bool  AllowDiskRequest;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int CallbackGetOneValue(void *userdata, int n_values, char **values, char **columns);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API exec functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CDB_UTILS_Exec(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
							 const char					*stmt)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_UTILS_Exec)
	DBENGINE_API_DbContext *db;
	char			*errmsg	= NULL;
	SYSTEM_STATUS	dbengine_status = 0U;
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	disk_status;
	
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }

	status = CDB_GetDb(client_id, &db);
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	(void) sem_wait(&g_DbengineSem);
	dbengine_status = DBENGINE_API_Exec(db, stmt, NULL, NULL, &errmsg);
	(void) sem_post(&g_DbengineSem);

	CDB_UTILS_CHECK_ERROR(dbengine_status, errmsg, stmt) /*lint !e534 DBENGINE_API_Free always returns true*/
	status = CDB_UTILS_ConvertStatus(dbengine_status);

	ATM_EXIT_POINT
	if (status != ATMLIB_MPL_CAT_STATUS_OK)
	{
		ATM_LOG_WARNING_2("Error found, status = 0x%x, dbengine status = 0x%x", status, dbengine_status);
	}
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(disk_status)) ? status : ATMLIB_MPL_CAT_STATUS_ERROR;
     }
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_UTILS_ExecOneValue(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
									 const char					*stmt,
									 int						*ret)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_UTILS_ExecOneValue)
	DBENGINE_API_DbContext *db;
	char			*errmsg	= NULL;
	SYSTEM_STATUS	dbengine_status = 0U;
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	disk_status;

    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }

	status = CDB_GetDb(client_id, &db);
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	(void) sem_wait(&g_DbengineSem);
	dbengine_status = DBENGINE_API_Exec(db, stmt, CallbackGetOneValue, ret, &errmsg);
	(void) sem_post(&g_DbengineSem);

	CDB_UTILS_CHECK_ERROR(dbengine_status, errmsg, stmt) /*lint !e534 DBENGINE_API_Free always returns true*/
	status = CDB_UTILS_ConvertStatus(dbengine_status);

	ATM_EXIT_POINT
	if (status != ATMLIB_MPL_CAT_STATUS_OK)
	{
		ATM_LOG_WARNING_2("Error found, status = 0x%x, dbengine status = 0x%x", status, dbengine_status);

	}
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(disk_status)) ? status : ATMLIB_MPL_CAT_STATUS_ERROR;
    }
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_UTILS_GetNumRowsChanged(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
										  uint32_t * num_of_rows)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_UTILS_GetNumRowsChanged)
	DBENGINE_API_DbContext *db;
	SYSTEM_STATUS	dbengine_status = 0U;
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	disk_status;

    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }
	status = CDB_GetDb(client_id, &db);
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	dbengine_status = DBENGINE_API_GetLineChanges(db, num_of_rows);
	status = CDB_UTILS_ConvertStatus(dbengine_status);

	ATM_EXIT_POINT
	if (status != ATMLIB_MPL_CAT_STATUS_OK)
	{
		ATM_LOG_WARNING_2("Error found, status = 0x%x, dbengine status = 0x%x", status, dbengine_status);

	}
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(disk_status)) ? status : ATMLIB_MPL_CAT_STATUS_ERROR;
    }
	return (status);
}

/*===========================================================================*/
bool CDB_UTILS_IsTableExist(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
							const char					*table_name)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_UTILS_IsTableExist)

	SYSTEM_STATUS status;
	char stmt[64] ;
	int val = 0 ;
	int ret_val;

	ret_val = snprintf(stmt, 63, "SELECT 1 FROM SQLITE_MASTER WHERE NAME=\'%s\'", table_name);
	stmt[63] = '\0';
	ATM_ASSERT(ret_val>0 && ret_val<64);
	status = CDB_UTILS_ExecOneValue(client_id, stmt, &val);
	return((status == ATMLIB_MPL_CAT_STATUS_OK) && ((uint32_t)val == 1U))?(bool)true:(bool)false;
}

/*===========================================================================*/
SYSTEM_STATUS CDB_UTILS_PropIdToColumnName(ATMLIB_MPL_CAT_PROP prop_id,
										   const char **column_name,
										   ATMLIB_MPL_CAT_OBJECT_TYPE * table_id)
{
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	if ( (prop_id > ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL) && (prop_id < E_ATMLIB_MPL_CAT_PROP_CMP_LAST) )
	{
		*column_name = CampColumnsNames[prop_id - (ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 1U)];
		*table_id   = ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN;
	}
	else if ( (prop_id > ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL) && (prop_id < E_ATMLIB_MPL_CAT_PROP_ADS_LAST) )
	{
		*column_name = AdsColumnsNames[prop_id - (ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 1U)];
		*table_id   = ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS;
	}
	else if ( (prop_id > ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL) && (prop_id < E_ATMLIB_MPL_CAT_PROP_INST_LAST) )
	{
		*column_name = InstColumnsNames[prop_id - (ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 1U)];
		*table_id   = ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE;
	}
	else if ( (prop_id > ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL) && (prop_id < E_ATMLIB_MPL_CAT_PROP_CAI_LAST) )
	{
		*column_name = CaiColumnsNames[prop_id - (ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 1U)];
		*table_id   = ATMLIB_MPL_CAT_OBJECT_TYPE_CAI;
	}
	else if ( (prop_id > ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL) && (prop_id < E_ATMLIB_MPL_CAT_PROP_CRD_LAST) )
	{
		*column_name = CrdColumnsNames[prop_id - (ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 1U)];
		*table_id   = ATMLIB_MPL_CAT_OBJECT_TYPE_CRD;
	}
	else
	{
		status = ATMLIB_MPL_CAT_STATUS_ERROR;
	}
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_UTILS_ConvertStatus(SYSTEM_STATUS dbengine_status)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_UTILS_ConvertStatus)

	SYSTEM_STATUS status;

	switch (dbengine_status)
	{
		case DBENGINE_API_STATUS_OK:		/* Successful result */
		case DBENGINE_API_STATUS_ROW:		/* sqlite3_step() has another row ready */
		case DBENGINE_API_STATUS_DONE:		/* sqlite3_step() has finished executing *//* Successful result */
			status = ATMLIB_MPL_CAT_STATUS_OK;
			break;

		case DBENGINE_API_STATUS_IOERR:				/* Some kind of disk I/O error occurred */
		case DBENGINE_API_STATUS_CORRUPT:			/* The database disk image is malformed */
		case DBENGINE_API_STATUS_CANTOPEN:			/* Unable to open the database file */
		case DBENGINE_API_STATUS_NOTADB:				/* File opened that is not a database file */
			/*status = XSTATUS_PDB_DISK_FAIL;*/
			status = ATMLIB_MPL_CAT_STATUS_ERROR;
			break;

		case DBENGINE_API_STATUS_NOMEM:				/* A malloc() failed */
			/*status = XSTATUS_PDB_NO_MEM;*/
			status = ATMLIB_MPL_CAT_STATUS_ERROR;
			break;

		case DBENGINE_API_STATUS_BUSY:				/* The database file is locked */
		case DBENGINE_API_STATUS_LOCKED:				/* A table in the database is locked */
			/*status = XSTATUS_PDB_BUSY;*/
			ATM_LOG_LOW_REPORT_0("DBEngineBusy");
			status = ATMLIB_MPL_CAT_STATUS_ERROR;
			break;

		default :
			status = ATMLIB_MPL_CAT_STATUS_ERROR;
			break;
	}

	return(status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @param[out] userdata
    @param[in] n_values
    @param[in] values
    @param[in] columns
    @return
*/
static int CallbackGetOneValue(void *userdata, int n_values, char **values, char **columns)
/*---------------------------------------------------------------------------*/
{
	int *ret = (int *) userdata ;

	if (n_values > 0)
	{
		*ret = atoi(values[0]) ;
	}
	return (0);
} /*lint !e818 columns & values cannot be const, because it's SQLite format*/

