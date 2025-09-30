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
#include "string.h"
#include "atm_debug.h"

/* project include files */
#include "cdb_select.h"
#include "atmlib_mpl_cat.h"
#include "dbengine_api.h"
#include "cdb_sspec.h"
#include "cdb_view.h"
#include "cdb_utils.h"
#include "atmlib_mpl_disk_man.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define	EXIT_IF_NOT_INIT	{ATM_XERR_CHECK_RAISE_P(IsCdbSelectInit, true, status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);}

#define MAX_SELECT_RESULTS_OBJECTS		3U
#define MAX_SELECT_STMT_SIZE			300U

typedef struct _CDB_SELECT_RESULTS
{
	uint32_t					handle;
	ATMLIB_MPL_CAT_CLIENT_ID	client_id;
	ATMLIB_MPL_CAT_SELECT_TYPE	select_type;
	DBENGINE_API_Stmt			*select_stmt_handle;
	char						*select_stmt;
}CDB_SELECT_RESULTS;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

extern bool                 AllowDiskRequest;

static bool					IsCdbSelectInit = false;
static CDB_SELECT_RESULTS	SelectResultsArray[MAX_SELECT_RESULTS_OBJECTS];
static char					SelectStmts[MAX_SELECT_RESULTS_OBJECTS][MAX_SELECT_STMT_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static CDB_SELECT_RESULTS*	GetNewSResults(void);
static CDB_SELECT_RESULTS*	GetSResultsFromHandle(uint32_t	handle);

static SYSTEM_STATUS BuildStmtAddFilter(char *stmt, const CDB_SELECT_SPEC *sspec);
static void BuildStmtFrom(char *stmt, ATMLIB_MPL_CAT_FILTER_TYPE filter_type);
static void BuildStmtOrderBy(char *stmt, ATMLIB_MPL_CAT_SORT_TYPE sort_type);

static SYSTEM_STATUS PropIdToColumnIndex(ATMLIB_MPL_CAT_PROP prop, bool is_join, int *column_index);
static SYSTEM_STATUS GetShortTableName(ATMLIB_MPL_CAT_OBJECT_TYPE table_id, const char **short_table_name);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Select(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									ATMLIB_MPL_CAT_VIEW_HANDLE			view,
									ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle,
									ATMLIB_MPL_CAT_SELECT_RESULTS		*select_results)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Select)
	SYSTEM_STATUS				status;
	SYSTEM_STATUS				disk_status;
    SYSTEM_STATUS				free_stat;
	CDB_SELECT_RESULTS			*select_obj;
	CDB_SELECT_SPEC				*sspec;
	ATMLIB_MPL_CAT_FILTER_TYPE	filter_type;
	ATMLIB_MPL_CAT_SORT_TYPE	sort_type;
	DBENGINE_API_DbContext		*db;
    char *errmsg = NULL;

	ATM_LOG_LOW_REPORT_0("Start");
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }
	EXIT_IF_NOT_INIT

	status = CDB_GetDb(client_id, &db);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);


	select_obj = GetNewSResults();
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	*select_results = select_obj->handle;

	sspec = CDB_SSPEC_GetSspecFromHandle(select_handle);

	ATM_XERR_CHECK_RAISE(sspec != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	select_obj->client_id = client_id;
	select_obj->select_type = sspec->select_type;

	/* build select statement */
	strcpy(select_obj->select_stmt, "SELECT * ");

	/* TDB - check if filter and sort are legal (depend in the select type) */
	status = CDB_VIEW_GetFilterType(view, &filter_type);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	BuildStmtFrom(select_obj->select_stmt, filter_type);

	status = BuildStmtAddFilter(select_obj->select_stmt, sspec);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = CDB_VIEW_GetSortType(view, &sort_type);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	BuildStmtOrderBy(select_obj->select_stmt, sort_type);

	/*make sure we do not exceed max size*/
	ATM_ASSERT(strlen(select_obj->select_stmt) < MAX_SELECT_STMT_SIZE);

	/* run the select */

	status = DBENGINE_API_Prepare(db, select_obj->select_stmt, -1, &(select_obj->select_stmt_handle), ((void *)0) );
    if (!SYSTEM_STATUS_IS_OK(status)){
        free_stat = DBENGINE_API_Errmsg(db,&errmsg);
        if (SYSTEM_STATUS_IS_OK(free_stat)){
           ATM_LOG_LOW_REPORT_3("DBENGINE_API_Prepare returns error: %s and status = 0x%x stmt %s",errmsg,status,select_obj->select_stmt);
            (void)DBENGINE_API_Free(errmsg);
        }
    }

	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = DBENGINE_API_Step(select_obj->select_stmt_handle);
	ATM_XERR_CHECK_RAISE_S(status != DBENGINE_API_STATUS_DONE, status, ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_ROW, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(disk_status)) ? status : ATMLIB_MPL_CAT_STATUS_ERROR;
    }
	/* TBD - error handling free the select_obj */
	return(status);
}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsFree(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsFree)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	/* relese the query handle */
	status = DBENGINE_API_Finalize(select_obj->select_stmt_handle);
	status = CDB_UTILS_ConvertStatus(status);

	select_obj->handle = CDB_HANDLE_ILLEGAL;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsNextRow(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsNextRow)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = DBENGINE_API_Step(select_obj->select_stmt_handle);
	ATM_XERR_CHECK_RAISE_S(status != DBENGINE_API_STATUS_DONE, status, ATMLIB_MPL_CAT_STATUS_END_OF_LIST);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_ROW, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetLong(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											  ATMLIB_MPL_CAT_PROP			prop,
											  uint32_t						*value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetLong)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;
	int32_t				ret_value;
	int					column_index;
	bool				is_join;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	is_join = (select_obj->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN) ? true : false;
	status = PropIdToColumnIndex(prop, is_join, &column_index);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = DBENGINE_API_ColumnInt(select_obj->select_stmt_handle, column_index, &ret_value);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	*value = (uint32_t)ret_value;
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetSignedLong(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											  ATMLIB_MPL_CAT_PROP			prop,
											  int32_t						*value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetSignedLong)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;
	int32_t				ret_value;
	int					column_index;
	bool				is_join;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	is_join = (select_obj->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN) ? true : false;
	status = PropIdToColumnIndex(prop, is_join, &column_index);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = DBENGINE_API_ColumnInt(select_obj->select_stmt_handle, column_index, &ret_value);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	*value = ret_value;
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetShort(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											  ATMLIB_MPL_CAT_PROP			prop,
											  uint16_t						*value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetShort)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;
	int32_t				ret_value;
	int					column_index;
	bool				is_join;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	is_join = (select_obj->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN) ? true : false;
	status = PropIdToColumnIndex(prop, is_join, &column_index);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = DBENGINE_API_ColumnInt(select_obj->select_stmt_handle, column_index, &ret_value);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	*value = (uint16_t)ret_value;
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetChar(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											 ATMLIB_MPL_CAT_PROP			prop,
											 uint8_t						*value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetChar)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;
	int32_t				ret_value;
	int					column_index;
	bool				is_join;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	is_join = (select_obj->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN) ? true : false;
	status = PropIdToColumnIndex(prop, is_join, &column_index);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = DBENGINE_API_ColumnInt(select_obj->select_stmt_handle, column_index, &ret_value);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	*value = (uint8_t)ret_value;
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetBool(ATMLIB_MPL_CAT_SELECT_RESULTS	select_results,
											 ATMLIB_MPL_CAT_PROP			prop,
											 bool							*value)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetBool)
	CDB_SELECT_RESULTS *select_obj;
	SYSTEM_STATUS		status;
	int32_t				ret_value;
	int					column_index;
	bool				is_join;

	EXIT_IF_NOT_INIT

	select_obj = GetSResultsFromHandle(select_results);
	ATM_XERR_CHECK_RAISE(select_obj != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	is_join = (select_obj->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN) ? true : false;
	status = PropIdToColumnIndex(prop, is_join, &column_index);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = DBENGINE_API_ColumnInt(select_obj->select_stmt_handle, column_index, &ret_value);
	ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	*value = (ret_value == 0) ? false : true;
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CDB_SELECT_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_SELECT_Init)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	uint8_t i;

	ATM_LOG_LOW_REPORT_0("Start");
	for(i=0U; i<MAX_SELECT_RESULTS_OBJECTS; i++)
	{
		SelectResultsArray[i].handle = CDB_HANDLE_ILLEGAL;
	}

	IsCdbSelectInit = true;

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_SELECT_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_SELECT_Term)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	IsCdbSelectInit = false;

	return(status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @return
*/
static CDB_SELECT_RESULTS*	GetNewSResults(void)
/*---------------------------------------------------------------------------*/
{
	static uint32_t		handle_base = CDB_HANDLE_INCREMENT;
	CDB_SELECT_RESULTS	*select_results = NULL;
	uint8_t					i = 0U;

	while ( (i<MAX_SELECT_RESULTS_OBJECTS) && (SelectResultsArray[i].handle != ATMLIB_MPL_CAT_HANDLE_INVALID) )
	{
		i++;
	}

	if (i<MAX_SELECT_RESULTS_OBJECTS)
	{
		memset(&SelectResultsArray[i], 0, sizeof(CDB_SELECT_RESULTS));
		SelectResultsArray[i].select_stmt = SelectStmts[i];
		SelectResultsArray[i].handle = handle_base + i;
		handle_base += CDB_HANDLE_INCREMENT;
		if (handle_base >= CDB_HANDLE_MAX_VALUE)
		{
			handle_base = CDB_HANDLE_INCREMENT;
		}

		select_results = &SelectResultsArray[i];
	}

	return(select_results);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] handle		A handle for a select results object
    @return
*/
static CDB_SELECT_RESULTS*	GetSResultsFromHandle(uint32_t	handle)
/*---------------------------------------------------------------------------*/
{
	CDB_SELECT_RESULTS	*select_results = NULL;
	uint32_t			indx;

	indx = CDB_HANDLE_INDEX(handle);
	if (indx < MAX_SELECT_RESULTS_OBJECTS)
	{
		select_results = &SelectResultsArray[indx];
	}
	return (select_results);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[out] stmt
    @param[in] sspec
    @return
*/
static SYSTEM_STATUS BuildStmtAddFilter(char *stmt, const CDB_SELECT_SPEC *sspec)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(BuildStmtAddFilter)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	const char		*column_name;
	uint8_t				i;
	ATMLIB_MPL_CAT_OBJECT_TYPE 	table_id;
	const char		*short_table_name;

	for(i=0U; i<CDB_SSPEC_MAX_PROPS; i++)
	{
		if (sspec->props_array[i] != E_ATMLIB_MPL_CAT_PROP_UNDEF)
		{	/* need to add this field*/
			status = CDB_UTILS_PropIdToColumnName(sspec->props_array[i], &column_name, &table_id);
			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

			status = GetShortTableName(table_id, &short_table_name);
			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

			switch(sspec->comparisons_array[i])
			{
				case E_ATMLIB_MPL_CAT_COMPARISON_EQUAL:
					sprintf(stmt+strlen(stmt), "%s.%s = %u AND   ", short_table_name, column_name, sspec->values_array[i]);
					break;
                case E_ATMLIB_MPL_CAT_COMPARISON_DIFFERENT:
                    sprintf(stmt+strlen(stmt), "%s.%s != %u AND   ", short_table_name, column_name, sspec->values_array[i]);
                    break;
				case E_ATMLIB_MPL_CAT_COMPARISON_GREATER:
					sprintf(stmt+strlen(stmt), "%s.%s > %u AND   ", short_table_name, column_name, sspec->values_array[i]);
					break;

				case E_ATMLIB_MPL_CAT_COMPARISON_LESS:
					sprintf(stmt+strlen(stmt), "%s.%s < %u AND   ", short_table_name, column_name, sspec->values_array[i]);
					break;

				default:
					break;
			}
		}
	}
	ATM_ASSERT(strlen(stmt) < MAX_SELECT_STMT_SIZE);
	stmt[strlen(stmt)-6U] = '\0';

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[out] stmt
    @param[in] view_handle		A handle for the view
    @return
*/
static void BuildStmtFrom(char *stmt, ATMLIB_MPL_CAT_FILTER_TYPE filter_type)

/*---------------------------------------------------------------------------*/
{
	switch(filter_type)
	{
		case ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS:
			strcat(stmt, "FROM camp CM WHERE ");
			break;

		case ATMLIB_MPL_CAT_FILTER_TYPE_ADS:
			strcat(stmt, "FROM ads A WHERE ");
			break;

		case ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES:
			strcat(stmt, "FROM instances I WHERE ");
			break;

		case ATMLIB_MPL_CAT_FILTER_TYPE_CAI:
			strcat(stmt, "FROM cai C WHERE ");
			break;

		case ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST:
			strcat(stmt, "FROM ads A, cai C, instances I WHERE A.campaign_id = C.campaign_id AND"
														" A.ad_id = C.ad_id AND"
														" I.ad_instance_id = C.ad_instance_id AND   ");
			break;
        case ATMLIB_MPL_CAT_FILTER_TYPE_CRD:
			strcat(stmt, "FROM crd CR WHERE ");
            break;

		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[out] stmt
    @param[in] view_handle		A handle for the view
    @return
*/
static void BuildStmtOrderBy(char *stmt, ATMLIB_MPL_CAT_SORT_TYPE sort_type)
/*---------------------------------------------------------------------------*/
{
	switch(sort_type)
	{
		case ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID:
			strcat(stmt, "ORDER BY CM.campaign_id ");
			break;

		case ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_EXPIRATION:
			strcat(stmt, "ORDER BY CM.end_time ");
			break;

		case ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER:
			strcat(stmt, "ORDER BY A.campaign_id, A.ad_order ");
			break;

		case ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_TIME:
			strcat(stmt, "ORDER BY A.campaign_id, A.start_date ");
			break;

		case ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN:
			strcat(stmt, "ORDER BY A.campaign_id, A.ad_id ");
			break;

		case ATMLIB_MPL_CAT_SORT_TYPE_INST_INSTANCE_ID:
			strcat(stmt, "ORDER BY I.instance_id ");
			break;

		case ATMLIB_MPL_CAT_SORT_TYPE_CAI_IDS:
			strcat(stmt, "ORDER BY C.campaign_id, C.ad_id, C.instance_id ");
			break;
        case ATMLIB_MPL_CAT_SORT_TYPE_CRD_EXPIRATION_DATE:
			strcat(stmt, "ORDER BY CR.EXPIRATION_DATE ");
			break;

		default:
			/* No need for order by */
			break;
	}
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[out] stmt
    @param[in] view_handle		A handle for the view
    @return
*/
static SYSTEM_STATUS PropIdToColumnIndex(ATMLIB_MPL_CAT_PROP prop, bool is_join, int *column_index)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PropIdToColumnIndex)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	int				join_offset = 0;

	/* TBD - add support for ENTRY_ID */
	if (prop < E_ATMLIB_MPL_CAT_PROP_CMP_LAST)
	{
		ATM_XERR_CHECK_RAISE(prop > ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
		*column_index = (prop - (ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 1U));
		join_offset = 0;
	}
	else if (prop < E_ATMLIB_MPL_CAT_PROP_ADS_LAST)
	{
		ATM_XERR_CHECK_RAISE(prop > ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
		*column_index = prop - (ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 1U);
		join_offset = 0;
	}
	else if (prop < E_ATMLIB_MPL_CAT_PROP_INST_LAST)
	{
		ATM_XERR_CHECK_RAISE(prop > ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
		*column_index = prop - (ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 1U);
		join_offset = 14;		/* TBD - + #ADS + #CAI */
	}
	else if (prop < E_ATMLIB_MPL_CAT_PROP_CAI_LAST)
	{
		ATM_XERR_CHECK_RAISE(prop > ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
		*column_index = prop - (ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 1U);
		join_offset = 10;		/* TBD  - + #ADS */
	}
	else if (prop < E_ATMLIB_MPL_CAT_PROP_CRD_LAST)
	{
		ATM_XERR_CHECK_RAISE(prop > ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
		*column_index = prop - (ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 1U);
		join_offset = 0;
	}
	else
	{
		status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
		ATM_XERR_GO_ZERO("prop not supported");
	}

	if (is_join == true)
	{
		*column_index = *column_index + join_offset;
	}

	ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] table_id
    @param[out] short_table_name		table name
    @return
*/
static SYSTEM_STATUS GetShortTableName(ATMLIB_MPL_CAT_OBJECT_TYPE table_id, const char **short_table_name)
{
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;

	switch (table_id)
	{
	case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS:
		*short_table_name = "A";
		break;
	case ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE:
		*short_table_name = "I";
		break;
	case ATMLIB_MPL_CAT_OBJECT_TYPE_CAI:
		*short_table_name = "C";
		break;
	case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN:
		*short_table_name = "CM";
		break;
    case ATMLIB_MPL_CAT_OBJECT_TYPE_CRD:
        *short_table_name = "CR";
         break;
	default:
		status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
    break;
	}
	return status;
}



