#include <stdio.h>
#include "CUnit.h"
#include "xtag_test_common.h"
#include "xtag_test_description.h"
#include "xtag_test_init_tests.h"

static CU_TestInfo TestArray_Init [] = {

// 1. Initialize debug, db, ctlg, xpushtask, signup, xtag modules.
	{ "[1] Initialise Dependent modules", TAG_TESTS_InitDebugModule},
	{ "[2] Initialise Db modules", TAG_TESTS_InitDBModules},
	{ "[3] Initialise catalog modules", TAG_TESTS_CATALOG_Init},
	{" [4] push process start", TAG_TESTS_XPUSH_START_TASK},
	{ "[5] Initialise signup module", TAG_TESTS_SIGNUP_Init},	
	{ "[6] Initialise Xtag modules", TAG_TESTS_XTAG_Init},

/* 2. Scenario to check the autotag.

	a. Add xtag items
	b. Add ctlg events
	c. Check for associated events	
*/
	{ "[7] Open Xtag component", TAG_TESTS_XTAG_OPEN},
	{ "[8] Add new items", TAG_TESTS_XTAG_ADDITEMS},
	{ "[9] Open the catalog component", TAG_TESTS_CTLG_OPEN},
	{ "[10] Add the new events", TAG_TESTS_CTLG_ADDITEMS},
	{ "[11] Check for associated events" , TAG_TESTS_CHECK_AUTO_TAGGED_EVENTS},


/* 3. Scenario to check the filter and sorting in xtag. */

	{ "[12] Filter the items based on different properties",TAG_TESTS_XTAG_FILTER_SORT},	
	{ "[13] untag one event", TAG_TESTS_XTAG_XTAG_UntagEvent},
	{ "[14] Delete one record ", TAG_TESTS_Delete_ENTRY},

	CU_TEST_INFO_NULL
};


static CU_TestInfo TestArray_Init_negative [] = {
	{ "[1] Create more tag views", TAG_TESTS_CREATE_MORE_ITEMS},
	{ "[2] Terminate Xtag", TAG_TESTS_XTAG_TERM}, 
	{ "[3] XDB term",TAG_TESTS_XDB_TERM},
	{ "[4] Delete all DB", TAG_TEST_DELETE_ALL_DB},
	CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArray[] = {
	{ XTAG_INIT_TERM_1, XTAG_TEST_NULL, XTAG_TEST_NULL, TestArray_Init},
	{ XTAG_NEGATIVE_SCENARIO, XTAG_TEST_NULL, XTAG_TEST_NULL, TestArray_Init_negative},
	CU_SUITE_INFO_NULL
};

//==================================================================


void XTAG_TEST_AddSuite_Init(void);

//==================================================================


void main(void)
{	
	printf("Start XTAG unit-test\n-------------------\n");

	/* initialize the CUnit test registry */
	CU_initialize_registry();// == CUE_SUCCESS);

	/* register tests suites */
	XTAG_TEST_AddSuite_Init();
	
	/* Run all tests using the automated interface */ 
	CU_set_output_filename("./XTAG"); //ConfigureOutput(); 
	CU_list_tests_to_file();
	CU_automated_run_tests();
	printf("\n*** %d/%d TEST(S) FAILED ***\n\n", CU_get_number_of_tests_failed(), CU_get_number_of_tests_run());

	/* End - Cleanup */
 	CU_cleanup_registry();
}


//==================================================================


void XTAG_TEST_AddSuite_Init(void)
{
	CU_register_suites(SuitesArray);
}


//==================================================================







































































