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
#include <stdio.h>
#include <string.h>
#include "atm_test_debug.h"

/* project include files */
#include "atm_test_mpl_cat_common.h"
#include "atm_test_common.h"
#include "atmlib_mpl_cat.h"
#include "cdb_sspec.h"
#include "cdb_view.h"
#include "cdb_utils.h"
#include "cdb_value_list.h"
#include "atmlib_mpl_properties.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_camp.h"
#include "tbl_db_ver.h"
#include "tbl_instances.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MPL_CAT_TEST_0		"[2.0]  Init the atm in mpl cat(set run level to pvr)"
#define MPL_CAT_TEST_99		"[2.99] Shutdown the atm in mpl cat(set run level to shutdown)"

#define MPL_CAT_TEST_1		"[2.0.1] Test Error API scenarios"		
#define MPL_CAT_TEST_2		"[2.0.2] Open DB file"
#define MPL_CAT_TEST_3		"[2.0.3] close DB file"

#define MPL_CAT_LP_TEST_0		"[2.LP.0] Lowpower: Init the atm in mpl cat(set run level to lowpower)"
#define MPL_CAT_LP_TEST_99		"[2.LP.99] Lowpower: Shutdown the atm in mpl cat(set run level to shutdown)"

#define MPL_CAT_LP_TEST_1		"[2.0.LP.1] Lowpower: Open DB file"
#define MPL_CAT_LP_TEST_2		"[2.0.LP.2] Lowpower: Re-Open DB file"
#define MPL_CAT_LP_TEST_3		"[2.0.LP.3] Lowpower: Delete Ram DB file"
#define MPL_CAT_LP_TEST_4		"[2.0.LP.4] Lowpower: Close DB file"

#define MAX_NUM_VLIST				2U
#define MAX_SELECT_RESULTS_OBJECTS		3U
#define MAX_NUM_VIEW_OBJECTS				18U

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);
static int Init_PrintLPTestName(void);

static void Test_OpenDb(void);
static void Test_CloseDb(void);
static void TestNotInitializedMplCat(void);
static void TestErrorsMplCat(void);

static void Test_ReOpenDb(void);
static void Test_DeleteRamDb(void);


/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_ErrorApis[] = {
	{ "[1] MPL CAT uninitialized", TestNotInitializedMplCat},
	{ "[3] Test wrong arguments scenarios",	TestErrorsMplCat},
	CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_OpenDB[] = {
	{ "[1] Open db",		Test_OpenDb},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CloseDB[] = {
	{ "[1] close db",		Test_CloseDb},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArrayPre[] = {
	{ MPL_CAT_TEST_1, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_ErrorApis},
	{ MPL_CAT_TEST_2, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_OpenDB},
	CU_SUITE_INFO_NULL
};

static CU_SuiteInfo SuitesArrayPost[] = {
	{ MPL_CAT_TEST_3, Init_PrintTestName,	 ATM_MPL_TEST_NULL, TestsArray_CloseDB},
	CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
	MPL_CAT_TEST_1,
	MPL_CAT_TEST_2,
	MPL_CAT_TEST_3,
	NULL
};

static CU_TestInfo TestsArray_ReOpenDB[] = {
	{ "[1] Re Open db",		Test_ReOpenDb},
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteRamDB[] = {
	{ "[1] Delete Ram db",		Test_DeleteRamDb},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArrayLowpowerPre[] = {
    { MPL_CAT_LP_TEST_1, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_OpenDB},
    { MPL_CAT_LP_TEST_2, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_ReOpenDB},
    CU_SUITE_INFO_NULL
};

static CU_SuiteInfo SuitesArrayLowpowerPost[] = {
    { MPL_CAT_LP_TEST_3, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_DeleteRamDB},
    { MPL_CAT_LP_TEST_4, Init_PrintLPTestName,	 ATM_MPL_TEST_NULL, TestsArray_CloseDB},
    CU_SUITE_INFO_NULL
};

static const char *TestsNamesLowpower[] = {
    MPL_CAT_LP_TEST_1,
    MPL_CAT_LP_TEST_2,
    MPL_CAT_LP_TEST_3,
    MPL_CAT_LP_TEST_4,
    NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_MplCat(void)
{
	/* init the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_CAT_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
														  ATM_TEST_RUN_LEVEL_PREPARE,
													      ATM_TEST_RUN_LEVEL_ACTIVE, 
														  ATM_TEST_RUN_LEVEL_PVR);
	/* open the bd file */
	CU_register_suites(SuitesArrayPre); 

	/* run mpl cat tests */
	ATM_MPL_TEST_AddSuite_Insert();
	ATM_MPL_TEST_AddSuite_CampSelect();
	ATM_MPL_TEST_AddSuite_AdsSelect();
	ATM_MPL_TEST_AddSuite_JoinSelect();
	ATM_MPL_TEST_AddSuite_CrdSelect();
	ATM_MPL_TEST_AddSuite_DBConsistency();
	/* close the bd file */
	CU_register_suites(SuitesArrayPost); 
	
	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_CAT_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
	
}

/*===========================================================================*/
void ATM_TEST_AddSuite_MplCat_Lowpower(void)
{
	/* init the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_CAT_LP_TEST_0, 5, ATM_TEST_RUN_LEVEL_INIT,
                                                                ATM_TEST_RUN_LEVEL_PREPARE,
                                                                ATM_TEST_RUN_LEVEL_ACTIVE,
                                                                ATM_TEST_RUN_LEVEL_PVR,
                                                                ATM_TEST_RUN_LEVEL_LOWPOWER);
	/* open the db file */
	CU_register_suites(SuitesArrayLowpowerPre);

	/* run mpl cat tests */
	ATM_MPL_TEST_AddSuite_Insert_Lowpower();
	ATM_MPL_TEST_AddSuite_CampSelect_Lowpower();
	ATM_MPL_TEST_AddSuite_AdsSelect_Lowpower();
	ATM_MPL_TEST_AddSuite_JoinSelect_Lowpower();
	ATM_MPL_TEST_AddSuite_CrdSelect_Lowpower();
	ATM_MPL_TEST_AddSuite_DBConsistency_Lowpower();
	/* close the db file */
	CU_register_suites(SuitesArrayLowpowerPost);

	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(MPL_CAT_LP_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;
 
	if (TestsNames[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNames[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return(0);
}

/*---------------------------------------------------------------------------*/
static int Init_PrintLPTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintLPTestName)
	static int i=0;

	if (TestsNamesLowpower[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNamesLowpower[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return(0);

}

/*---------------------------------------------------------------------------*/
static void Test_OpenDb(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_OpenDb)
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_CAT_OpenDbFile();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void Test_CloseDb(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Test_CloseDb)
	SYSTEM_STATUS status;
	status = ATMLIB_MPL_CAT_CloseDbFile();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
}

static void Test_ReOpenDb(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(Test_ReOpenDb)
    SYSTEM_STATUS status;
    bool AllowDiskRequest = false;
    status = ATMLIB_MPL_CAT_ReOpenDbFile(true, &AllowDiskRequest);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
}

static void Test_DeleteRamDb(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(Test_DeleteRamDb)
    SYSTEM_STATUS status;
    status = ATMLIB_MPL_CAT_DeleteRamDbFile();
    /* Validate with error check, assume DB files are same in source and destination, so return as error from above function*/
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
static void TestNotInitializedMplCat(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestNotInitializedMplCat)
	SYSTEM_STATUS status;

	int num_instances = 0;
	bool is_valid = false;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	values;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST  value_list;
	uint32_t	tmp_uint = 0;
	uint16_t	tmp_ushort = 0;
	uint8_t	tmp_uchar = 0;
	bool	tmp_bool = false;

	status = ATMLIB_MPL_CAT_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_CheckDbInstanceEntries(&num_instances);
	CU_ASSERT(!SYSTEM_STATUS_IS_OK(status));

	status = ATMLIB_MPL_CAT_CheckDbIntegrity(&is_valid);
	CU_ASSERT(false == is_valid);

	status = ATMLIB_MPL_CAT_BeginTransaction(0U);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_Commit(0U);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_RollBack(0U);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, values);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, values);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, hSelect, &select_results);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_SResultsFree(select_results);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_SResultsGetLong(select_results ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	status = ATMLIB_MPL_CAT_SResultsGetShort(select_results ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_ushort);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	status = ATMLIB_MPL_CAT_SResultsGetChar(select_results ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_uchar);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	status = ATMLIB_MPL_CAT_SResultsGetBool(select_results ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &hSelect);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, tmp_uint);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
 
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec(&view_spec);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_FreeView(view_spec);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &value_list);							
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_VlistFree(value_list);							
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_VlistSetLong(value_list, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	status = ATMLIB_MPL_CAT_VlistSetShort(value_list, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_ushort);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	status = ATMLIB_MPL_CAT_VlistSetChar(value_list, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_uchar);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);
	status = ATMLIB_MPL_CAT_VlistSetBool(value_list, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_NOT_INIT);

	status = ATMLIB_MPL_CAT_Term();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

}
/*---------------------------------------------------------------------------*/
static void TestErrorsMplCat(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(TestErrorsMplCat)
	SYSTEM_STATUS status;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	values;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST  value_list;
	uint32_t	tmp_uint = 0;
	uint16_t	tmp_ushort = 0;
	uint8_t	tmp_uchar = 0;
	char tmp_char;
	const char	*column_name;
	int tmp_int;
	bool	tmp_bool = false;
	ATMLIB_MPL_CAT_SELECT_USER_FUNC	 select_user_func;
	CDB_SELECT_SPEC	*pCdb_select_spec;
	ATMLIB_MPL_CAT_FILTER_TYPE filter_type;
	ATMLIB_MPL_CAT_SORT_TYPE sort_type;
	CDB_VLIST	*pCdb_vlist;
	DBENGINE_API_DbContext *DbContext;
	ATMLIB_MPL_CAT_OBJECT_TYPE dummy;

	status =  ATMLIB_MPL_CAT_Init();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_CheckDbInstanceEntries(NULL);
	CU_ASSERT(!SYSTEM_STATUS_IS_OK(status));

	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, MAX_NUM_VLIST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_UNDEF, MAX_NUM_VLIST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, MAX_NUM_VLIST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_UNDEF, hSelect, values);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, values);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, hSelect, &select_results);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_SResultsFree(MAX_SELECT_RESULTS_OBJECTS);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_SResultsNextRow(MAX_SELECT_RESULTS_OBJECTS);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_SResultsGetLong(MAX_SELECT_RESULTS_OBJECTS ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status = ATMLIB_MPL_CAT_SResultsGetShort(MAX_SELECT_RESULTS_OBJECTS ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_ushort);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status = ATMLIB_MPL_CAT_SResultsGetChar(MAX_SELECT_RESULTS_OBJECTS ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_uchar);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status = ATMLIB_MPL_CAT_SResultsGetBool(MAX_SELECT_RESULTS_OBJECTS ,E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &tmp_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_UNDEF, &hSelect);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);


    /* Test select spec handle that has already been freed */
    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,  E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, tmp_uint);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

    pCdb_select_spec = CDB_SSPEC_GetSspecFromHandle(hSelect);
    ATM_TEST_CU_CHECK_P(pCdb_select_spec, NULL);


    /* Test invalid select spec handle */
    hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, tmp_uint);
    ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

    pCdb_select_spec = CDB_SSPEC_GetSspecFromHandle(hSelect);
    ATM_TEST_CU_CHECK_P(pCdb_select_spec, NULL);


	status = ATMLIB_MPL_CAT_AddSelectUserFunction(hSelect,  select_user_func, tmp_uint, tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_FreeViewspec(14);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_FreeViewspec(MAX_NUM_VIEW_OBJECTS);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_SetViewFilterType(MAX_NUM_VIEW_OBJECTS, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_SetViewSortType(MAX_NUM_VIEW_OBJECTS, ATMLIB_MPL_CAT_SORT_TYPE_NONE);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_NewView(14, &view);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status = ATMLIB_MPL_CAT_NewView(MAX_NUM_VIEW_OBJECTS, &view);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_FreeView(MAX_NUM_VIEW_OBJECTS);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = CDB_VIEW_GetFilterType(MAX_NUM_VIEW_OBJECTS, &filter_type);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = CDB_VIEW_GetSortType(MAX_NUM_VIEW_OBJECTS, &sort_type);	
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_UNDEF, &value_list);							
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CAT_VlistFree(MAX_NUM_VLIST);							
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_VlistSetLong(MAX_NUM_VLIST, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetShort(MAX_NUM_VLIST, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_ushort);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetChar(MAX_NUM_VLIST, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_uchar);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetBool(MAX_NUM_VLIST, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	tmp_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &value_list);							

	status = ATMLIB_MPL_CAT_VlistSetLong(value_list, E_ATMLIB_MPL_CAT_PROP_UNDEF,	tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetShort(value_list, E_ATMLIB_MPL_CAT_PROP_UNDEF,	tmp_ushort);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetChar(value_list, E_ATMLIB_MPL_CAT_PROP_UNDEF,	tmp_uchar);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetBool(value_list, E_ATMLIB_MPL_CAT_PROP_UNDEF,	tmp_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetLong(value_list, 0xFFFFFFFU, tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetShort(value_list, 0xFFFFFFFU,	tmp_ushort);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetChar(value_list, 0xFFFFFFFU,	tmp_uchar);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetBool(value_list, 0xFFFFFFFU,	tmp_bool);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetOperand(value_list, 0xFFFFFFFU,	E_ATMLIB_MPL_CAT_OPERAND_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetOperand(value_list, E_ATMLIB_MPL_CAT_PROP_UNDEF, E_ATMLIB_MPL_CAT_OPERAND_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_VlistSetOperand(value_list, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, E_ATMLIB_MPL_CAT_OPERAND_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	pCdb_vlist = CDB_VLIST_GetVlistFromHandle(MAX_NUM_VLIST);
	CU_ASSERT(pCdb_vlist == NULL);

	status = CDB_GetDb(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, &DbContext);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = CDB_UTILS_Exec(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, &tmp_char);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = CDB_UTILS_ExecOneValue(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, &tmp_char, &tmp_int);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status = CDB_UTILS_GetNumRowsChanged(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, &tmp_uint);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	tmp_bool = CDB_UTILS_IsTableExist(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, &tmp_char);
	ATM_TEST_CU_CHECK_P(tmp_bool, false);

	status =  CDB_UTILS_PropIdToColumnName(ATMLIB_MPL_CAT_PROP_RANGE_END_CAI_TBL, &column_name, &dummy);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);

	status =  CDB_UTILS_ConvertStatus(0xFFFFFFFFU);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
	
	status =  TBL_ADS_CreateTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST,0U);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_ADS_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_CAI_CreateTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_CAI_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_CAMP_CreateTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST,0);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_CAMP_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_DB_VER_CreateTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_DB_VER_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_DB_VER_SetDbVersion(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, 0U);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_INSTANCES_CreateTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_INSTANCES_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

	status =  TBL_CRD_CreateTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	status =  TBL_CRD_CleanTable(E_ATMLIB_MPL_CAT_CLIENT_ID_LAST);
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);

    

    

	status =  ATMLIB_MPL_CAT_Init();
	ATM_TEST_CU_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_ERROR);
}
