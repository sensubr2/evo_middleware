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

/* project include files */
#include "atmlib_mpl_cat.h"
#include "cdb_common.h"
#include "cdb_utils.h"
#include "cdb_sspec.h"
#include "cdb_value_list.h"
#include "tbl_camp.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_instances.h"
#include "tbl_crd.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define	EXIT_IF_NOT_INIT		{ATM_XERR_CHECK_RAISE((CDB_IsInitialized()==true), status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);}

#define MAX_NUM_VIEW_OBJECTS				14U


typedef struct _CDB_VIEW
{
	uint32_t					handle;
	ATMLIB_MPL_CAT_SORT_TYPE	sort;
	ATMLIB_MPL_CAT_FILTER_TYPE	filter;
	bool						is_spec;
}CDB_VIEW;



/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define SQL_QUERY_SELECT_ALL_CAI				   "select count (*) from cai"
#define SQL_QUERY_SELECT_JOIN_CAI_ADS_INSTANCES	   "select count (1) from cai, ads, instances where cai.ad_id = ads.ad_id and cai.campaign_id = ads.campaign_id and cai.ad_instance_id = instances.ad_instance_id"

#define SQL_QUERY_SELECT_ALL_REFERENCED_INSTANCES  "select count (*) from instances where instances.reference_count > 0"
#define SQL_QUERY_SELECT_ALL_INSTANCES			   "select count (*) from instances"
#define SQL_QUERY_SELECT_DISTINCT_INSTANCES_IN_CAI "select count (distinct cai.ad_instance_id) from cai"

#define SQL_QUERY_SELECT_ALL_CMPS				    "select count (*) from camp where camp.type != 2" /*sustitution and Parent only, not live*/
#define SQL_QUERY_SELECT_DISTINCT_CMPS_IN_ADS 	    "select count (distinct ads.campaign_id) from ads"

#define SQL_QUERY_SELECT_ALL_ADS				    "select count (*) from ads"
#define SQL_QUERY_SELECT_DISTINCT_CMPS_ADS_IN_CAI   "select count (1) from (select distinct cai.campaign_id, cai.ad_id from cai)"




/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS CheckCAIVsAdsAndInstances(void);

static SYSTEM_STATUS CheckInstancesVsCAI(void);

static SYSTEM_STATUS CheckAdsVsCamp(void);

static SYSTEM_STATUS CheckAdsVsCAI(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

SYSTEM_STATUS ATMLIB_MPL_CAT_CheckDbInstanceEntries(int *num_of_instances_in_db)
{
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;

	status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
						   SQL_QUERY_SELECT_ALL_REFERENCED_INSTANCES,
						   num_of_instances_in_db);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CheckDbIntegrity(bool *is_valid)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CheckDbIntegrity)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	
	*is_valid = true;
	
	/*(1) Check that the number of entries in CAI = number of entries in Join(CAI, ADS, INSTANCES)*/
	status = CheckCAIVsAdsAndInstances();
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, *is_valid, false);
	
	/*(2) all entries in INSTANCE should have at least one matching row in CAI*/
	status = CheckInstancesVsCAI();
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, *is_valid, false);
	
	/*(3) all entries in CAMP have entries in ADS*/
	status = CheckAdsVsCamp();
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, *is_valid, false);
	
	/*(4) all entries in ADS have entries in CAI*/
	status = CheckAdsVsCAI();
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, *is_valid, false);
	
	ATM_EXIT_POINT
    /* The previous version of this function expected the above checks to give
       ATMLIB_MPL_CAT_STATUS_DB_CORRUPTION if the database was corrupted.  A
       status of error can equally signal database corruption, which is caught by
       each of the CHECK_RAISE_P macros.  It is enough for this macro to set 
       is_valid to false.
    */
	return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_BeginTransaction(ATMLIB_MPL_CAT_CLIENT_ID	 client_id)
{	
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_BeginTransaction)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;

	EXIT_IF_NOT_INIT
    status = CDB_UTILS_Exec(client_id, "BEGIN IMMEDIATE TRANSACTION");
	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Commit(ATMLIB_MPL_CAT_CLIENT_ID	client_id)
{	
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Commit)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;

	EXIT_IF_NOT_INIT
	status = CDB_UTILS_Exec(client_id, "END TRANSACTION");
	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_RollBack(ATMLIB_MPL_CAT_CLIENT_ID	  client_id)
{	
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_RollBack)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
    EXIT_IF_NOT_INIT
	status = CDB_UTILS_Exec(client_id, "ROLLBACK");
	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Insert(ATMLIB_MPL_CAT_CLIENT_ID		client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE		object_type,
									 ATMLIB_MPL_CAT_VIEW_VALUE_LIST	value_list)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Insert)
	SYSTEM_STATUS	status;
	CDB_VLIST*		vlist;
	
	EXIT_IF_NOT_INIT

	ATM_LOG_LOW_REPORT_0("Start");
	vlist = CDB_VLIST_GetVlistFromHandle(value_list);
	ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(object_type, vlist->object_type, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	switch(object_type)
	{
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN:
			status = TBL_CAMP_InsertRecord(client_id, vlist);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS:
			status = TBL_ADS_InsertRecord(client_id, vlist);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE:
			status = TBL_INSTANCES_InsertRecord(client_id, vlist);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAI:
			status = TBL_CAI_InsertRecord(client_id, vlist);
			break;
            
        case ATMLIB_MPL_CAT_OBJECT_TYPE_CRD:
            status = TBL_CRD_InsertRecord(client_id,vlist);
            break;
            
		default:
			ATM_LOG_ERROR_1("object type [%d] not supported", object_type);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
	}

	ATM_EXIT_POINT
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Update(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE			object_type,
									 ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle,
									 ATMLIB_MPL_CAT_VIEW_VALUE_LIST		value_list)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Update)
	SYSTEM_STATUS	status;
	CDB_SELECT_SPEC	*sspec;
	CDB_VLIST		*vlist;
	bool			is_all_mandatory_set;
	uint32_t		num_of_changes = 0U;
	
	EXIT_IF_NOT_INIT

	ATM_LOG_LOW_REPORT_0("Start");
	vlist = CDB_VLIST_GetVlistFromHandle(value_list);
	ATM_XERR_CHECK_RAISE(vlist != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(object_type, vlist->object_type, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	is_all_mandatory_set = CDB_SSPEC_IsAllMandatorySet(select_handle);
	sspec = CDB_SSPEC_GetSspecFromHandle(select_handle);
	ATM_XERR_CHECK_RAISE(sspec != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(is_all_mandatory_set, true, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	switch(object_type)
	{
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN) ||
                                   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CMP_COPY_ROTATION) ||
								  (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)),
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_CAMP_UpdateRecord(client_id, sspec, vlist);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN) || 
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS) ||
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)),
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_ADS_UpdateRecord(client_id, sspec, vlist);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES) ||
								  (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)), 
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_INSTANCES_UpdateRecord(client_id, sspec, vlist);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAI:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN) || 
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CAI_INSTANCE) ||
                                   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_ADS) ||
                                   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_INSTANCE) ||
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)), 
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_CAI_UpdateRecord(client_id, sspec, vlist);
			break;
            
         case ATMLIB_MPL_CAT_OBJECT_TYPE_CRD:
             ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD) ||
                                   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)),
                                  status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
             status = TBL_CRD_UpdateRecord(client_id, sspec, vlist);
             break;            

		default:
			ATM_LOG_ERROR_1("object type [%d] not supported", object_type);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
	}
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = CDB_UTILS_GetNumRowsChanged(client_id, &num_of_changes);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = (num_of_changes > 0U) ? status : ATMLIB_MPL_CAT_STATUS_NOT_FOUND;

	ATM_EXIT_POINT
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Delete(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE			object_type,
									 ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Delete)
	SYSTEM_STATUS	status;
	CDB_SELECT_SPEC	*sspec;
	bool			is_all_mandatory_set;
	uint32_t		num_of_changes = 0U;
	
	EXIT_IF_NOT_INIT

	ATM_LOG_LOW_REPORT_0("Start");
	is_all_mandatory_set = CDB_SSPEC_IsAllMandatorySet(select_handle);
	sspec = CDB_SSPEC_GetSspecFromHandle(select_handle);
	ATM_XERR_CHECK_RAISE(sspec != NULL, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(is_all_mandatory_set, true, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	switch(object_type)
	{
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN) ||
								   (sspec->select_type ==ATMLIB_MPL_CAT_SELECT_TYPE_ALL)), 
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_CAMP_DeleteRecord(client_id, sspec);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN) || 
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS) ||
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)),  
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_ADS_DeleteRecord(client_id, sspec);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES) ||
								  (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)), 
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_INSTANCES_DeleteRecord(client_id, sspec);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CAI:
			ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN) || 
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CAI_INSTANCE) ||
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)), 
								 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_CAI_DeleteRecord(client_id, sspec);
			break;	

		case ATMLIB_MPL_CAT_OBJECT_TYPE_CRD:
            ATM_XERR_CHECK_RAISE( ((sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD) ||
								   (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_EXPIRED_CRD) ||
                                  (sspec->select_type == ATMLIB_MPL_CAT_SELECT_TYPE_ALL)),
                                 status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
			status = TBL_CRD_DeleteRecord(client_id, sspec);
			break;	

		default:
			ATM_LOG_ERROR_1("object type [%d] not supported", object_type);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
	}
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = CDB_UTILS_GetNumRowsChanged(client_id, &num_of_changes);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = (num_of_changes > 0U) ? status : ATMLIB_MPL_CAT_STATUS_NOT_FOUND;
	
	ATM_EXIT_POINT
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Count(ATMLIB_MPL_CAT_CLIENT_ID			client_id,
									 ATMLIB_MPL_CAT_OBJECT_TYPE			object_type,
									 uint32_t                           *number_of_rows)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Count)
	SYSTEM_STATUS	status;
	
	EXIT_IF_NOT_INIT

	ATM_LOG_LOW_REPORT_0("Start");

	switch(object_type)
	{
		case ATMLIB_MPL_CAT_OBJECT_TYPE_CRD:
			status = TBL_CRD_CountRecords(client_id, number_of_rows);
			break;	

		default:
			ATM_LOG_ERROR_1("object type [%d] not supported", object_type);
			status = ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS;
			break;
	}
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    
	ATM_LOG_LOW_REPORT_1("Number of rows:%d",*number_of_rows);
		
	ATM_EXIT_POINT
	return (status);
}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckCAIVsAdsAndInstances(void)
{
    ATM_DEBUG_DEFINE_FUNC(CheckCAIVsAdsAndInstances)
    SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
    int num_entries_in_cai = 0;
    int num_entries_in_join_tbls = 0; /* num entries in join(ads, cai, instances)*/

    /*client_id is E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK*/	
    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_ALL_CAI,
                                    &num_entries_in_cai);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_JOIN_CAI_ADS_INSTANCES,
                                    &num_entries_in_join_tbls);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    if(num_entries_in_cai != num_entries_in_join_tbls)
    {
        ATM_LOG_LOW_REPORT_2("DB inconsistency. num_entries_in_cai:[%d], num_entries_in_join_tbls:[%d]", 
                              num_entries_in_cai, 
                              num_entries_in_join_tbls);
        status = ATMLIB_MPL_CAT_STATUS_DB_CORRUPTION;
    }

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckInstancesVsCAI(void)
{
    ATM_DEBUG_DEFINE_FUNC(CheckCAIVsAdsAndInstances)
    SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
    int num_distinct_instances_in_cai = 0;
    int num_entries_in_instances = 0;

    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_DISTINCT_INSTANCES_IN_CAI,
                                    &num_distinct_instances_in_cai);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_ALL_INSTANCES,
                                    &num_entries_in_instances);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    if(num_distinct_instances_in_cai != num_entries_in_instances)
    {
        ATM_LOG_LOW_REPORT_2("DB inconsistency. num_distinct_instances_in_cai:[%d], num_entries_in_instances:[%d]", 
                              num_distinct_instances_in_cai, 
                              num_entries_in_instances);
        status = ATMLIB_MPL_CAT_STATUS_DB_CORRUPTION;
    }

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckAdsVsCamp(void)
{
    ATM_DEBUG_DEFINE_FUNC(CheckAdsVsCamp)
    SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
    int num_distinct_cmps_in_ads = 0;
    int num_entries_in_camp = 0;

    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_DISTINCT_CMPS_IN_ADS,
                                    &num_distinct_cmps_in_ads);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    /*we only want to count campaigns that are SUBSTITUTION and PARENT, since LIVE campaigns do not have ad_ids*/	
    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_ALL_CMPS,
                                    &num_entries_in_camp);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    if(num_distinct_cmps_in_ads != num_entries_in_camp)
    {
        ATM_LOG_LOW_REPORT_2("DB inconsistency. num_distinct_cmps_in_ads:[%d], num_entries_in_camp:[%d]", 
                              num_distinct_cmps_in_ads, 
                              num_entries_in_camp);
        status = ATMLIB_MPL_CAT_STATUS_DB_CORRUPTION;
    }

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckAdsVsCAI(void)
{
    ATM_DEBUG_DEFINE_FUNC(CheckAdsVsCAI)
    SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
    int num_ad_camp_ads_in_cai = 0;
    int num_entries_in_ads = 0;

    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_DISTINCT_CMPS_ADS_IN_CAI,
                                    &num_ad_camp_ads_in_cai);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_DB_CONSISTENCY_CHECK,
                                    SQL_QUERY_SELECT_ALL_ADS,
                                    &num_entries_in_ads);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    if(num_ad_camp_ads_in_cai != num_entries_in_ads)
    {
        ATM_LOG_LOW_REPORT_2("DB inconsistency. num_ad_camp_ads_in_cai:[%d], num_entries_in_ads:[%d]", 
                              num_ad_camp_ads_in_cai, 
                              num_entries_in_ads);
        status = ATMLIB_MPL_CAT_STATUS_DB_CORRUPTION;
    }

    ATM_EXIT_POINT
    return status;
}

