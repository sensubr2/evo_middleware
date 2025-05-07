#ifdef XTVSER_FEATURE_XTAG
#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "xdebug_ng.h"
#include "PcdbTestCommon.h"
#include "gsa.h"

#define XCAT_MAX_TEST_CASES 10

XDEBUG_DEFINE_FILE("Pcdb_tagging_test_fns.c", PCDB);
#ifdef XTVSER_FEATURE_XTAG
extern XCLIENT_ID pcdbClientID;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XTAG_VIEW_HANDLE        PCDB_XTagHandle;


/* 
 1st entry - associated with 64 tags
 2nd entry - associated with the 1st tag alone 
 3rd entry - associated with the 33rd tag alone
 4th entry - not associated with any tag
 5th entry - associated with 64th tag alone
 6th entry - associated with 32nd tag alone
 7th entry - associated with 2nd and 3rd tag
 8th entry - associated with 2nd and 3rd tag
 9th entry - associated with 33rd and 34th tag
 10th entry - associated with 33rd and 34th tag 
*/
PUBFUNC void PCDBTest_TestCaseTag1(void);
PUBFUNC void PCDBTest_TestCaseTag2(void);
PUBFUNC void PCDBTest_TestCaseTag3(void);
PUBFUNC void PCDBTest_TestCaseTag4(void);
PUBFUNC void PCDBTest_TestCaseTag5(void);
PUBFUNC void PCDBTest_TestCaseTag6(void);
PUBFUNC void PCDBTest_TestCaseTag7(void);
PUBFUNC void PCDBTest_TestCaseTag8(void);
PUBFUNC void PCDBTest_TestCaseTag9(void);
PUBFUNC void PCDBTest_TestCaseTag10(void);
PRVFUNC int PCDB_Test_Tagging_SuitInit(void);
PRVFUNC int PCDB_Test_Tagging_SuitClean(void);


CU_TestInfo Pcdb_Comp_Tagging_Test_list[] = {
	{"[0.1] To populate the tag entries",PCDBTest_TestCaseTag1},		
	{"[0.2] To get the list of tags by passing an empty string",PCDBTest_TestCaseTag2},
	{"[0.3] To get the list of tags by passing a partial string",PCDBTest_TestCaseTag3},
	{"[0.4] To get the list of tags by passing a full string",PCDBTest_TestCaseTag4},
	{"[0.5] To filter events associated with a particular tag ( one event associated with one tag)",PCDBTest_TestCaseTag5},
	{"[0.6] To filter events associated with a particular tag ( multiple tagging)",PCDBTest_TestCaseTag6},
	{"[0.7] To get the list of tags by passing an empty string (plain string)",PCDBTest_TestCaseTag7},
	{"[0.8] To get the list of tags by passing a partial string (plain string)",PCDBTest_TestCaseTag8},
	{"[0.9] To filter events associated with a particular tag ( one event associated with one tag) (plain string)",PCDBTest_TestCaseTag9},
	{"[0.10] To test the tag updates",PCDBTest_TestCaseTag10},
	CU_TEST_INFO_NULL
};

CU_SuiteInfo Pcdb_Tagging_Test_Suite[] = {
  	{ "PCDB Taggging Test Suite", PCDB_Test_Tagging_SuitInit,
	PCDB_Test_Tagging_SuitClean, Pcdb_Comp_Tagging_Test_list 
	},
	CU_SUITE_INFO_NULL
};

CTLG_TAG_PARTIAL_ENTRY gXcatTestTagStruct[XCAT_MAX_TEST_CASES] = {
	{"X-Men",
        "X-Men",
     E_XRECORD_BOOKING_STATUS_RECORDING,
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
    E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
        0,
        0,
        0,
        0,
     1234,
    1230,
     1100,
     0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
     0,
     1,
     1,
     1,
     1,
     1,
    1000,
        12345,
		0,
		400,
		0,
		0,
		4294967295,
		4294967295
    },

     {"X-Men",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_RECORDING,
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
     0,
        0,
        0,
        0,  
     1234,
    1231,
        100,
        0,
     1295011800,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     1,
     1,
     0,
     1,
     1,
    1010,
        12345,
		0,
		500,
		0,
		0,
		1,
		0
    },

     {"X-Men",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_TO_RECORD,
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
    E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
     F_XBOOKING_TYPE_EXPLICIT,
        0,
     1,
        0,
        0,
        0,
    1,
     1234,
    1232,
        109,
     0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     0,
     0,
     0,
     1,
        1,
    1005,
        12345,
		0,
		300,
		0,
		0,
		0,
		1
    },

     {"The Shawshank Redemption",
     "The Shawshank Redemption",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
        0,
     1,
        0,
        0,  
        0,
    1,
     1234,
    1233,
        100,
        0,
     1295011700,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
     1,
     1,
     1,
     1,
        0,  
        0,
    1002,
        12345,
		0,
		200,
		0,
		0,
		0,
		0
    },

     {"Goodfellas",
     "Goodfellas",
    E_XRECORD_BOOKING_STATUS_ENDING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
        0,
        0,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
    F_XBOOKING_TYPE_PUSH,
        0,  
     1,
        0,
        0,
        0,
        0,
     1234,
    1234,
        200,
        0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,  
     1,
        0,
        1,
     0,
     0,
    1900,
        12345,
		0,
		100,
		0,
		0,
		0,
		2147483648
    },

     {"3 Idiots",
     "3 Idiots",
    E_XRECORD_BOOKING_STATUS_ENDED,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
    F_XBOOKING_TYPE_SERIES,
        0,
     1,
        0,
        0,  
        0,
        0,
     1234,
    1235,
        200,
        0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,
     1,
     1,
        0,  
     1,
     1,
    1801,
        12345,
		0,
		100,
		0,
		0,
		2147483648,
		0
    },

     {"Shutter Island",
     "Shutter Island",
     E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
        0,
        0,
    1,
        0,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
     0,
     0,
     1234,
    1236,
        200,
        0,
        1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
     1,
     1,
     1,
        0,  
        0,
        1,
    1907,
        12345,
		0,
		100,
		0,
		0,
		6,
		0
    },

     {"Roman Holiday",
     "Roman Holiday",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
     0,
     0,
     1234,
    1237,
     100,
        0,
     1295011700,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
        0,
        0,
     1,
        0,
        0,
        0,
    1056,
        12345,
		0,
		200,
		0,
		0,
		6,
		0
    },

     {"In the Name of the Father",
     "In the Name of the Father",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
     E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
    1,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
        0,
        0,
     1234,
    1238,
        1100,
        0,  
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
        1,
     1,
     1,
     1,
     1,
     0,
    1180,
        12345,
		0,
		400,
		0,
		0,
		0,
		3
    },

     {"Ratatouille",
     "Ratatouille",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_ENDED,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
    1,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
        0,
        0,
     1234,
    1239,
        100,
        0,
     1295011800,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,
        0,
        0,
     1,
        0,
     1,
    1523,
        12345,
		0,
		500,
		0,
		0,
		0,
		3
    },


};


/* List of tags */
CTLG_TAG_ENTRY tag_list[64] = {
	{ 0 , "ACTION" },
	{ 1 , "Novel" },
	{ 2 , "Poem" },
	{ 3 , "Drama" },
	{ 4 , "Short story" },
	{ 5 , "Novella" },
	{ 6 , "Romance" },
	{ 7 , "Satire" },
	{ 8 , "Tragedy" },
	{ 9 , "Comedy" },
	{ 10 , "Tragicomedy" },
	{ 11 , "Fable" },
	{ 12 , "Fairy tale" },
	{ 13 , "Fantasy" },
	{ 14 , "Fiction narrative" },
	{ 15 , "Fiction in verse" },
	{ 16 , "Folklore" },
	{ 17 , "Historical fiction" },
	{ 18 , "Horror" },
	{ 19 , "Humor " },
	{ 20 , "Legend" },
	{ 21 , "Mystery " },
	{ 22 , "Mythology" },
	{ 23 , "Poetry" },
	{ 24 , "Realistic fiction" },
	{ 25 , "Science fiction" },
	{ 26 , "Tall tale " },
	{ 27 , "Autobiography" },
	{ 28 , "biography" },
	{ 29 , "Essay " },
	{ 30 , "Narrative nonfiction" },
	{ 31 , "Speech " },
	{ 32 , "Textbook" },
	{ 33 , "Absurdist fiction" },
	{ 34 , "Literary nonsense" },
	{ 35 , "Adventure novel" },
	{ 36 , "Epic" },
	{ 37 , "Imaginary voyage" },
	{ 38 , "Lost World" },
	{ 39 , "Men's adventure" },
	{ 40 , "Milesian tale" },
	{ 41 , "Picaresque novel " },
	{ 42 , "Robinsonade" },
	{ 43 , "Apocalyptic robinsonade" },
	{ 44 , "Science fiction robinsonade" },
	{ 45 , "Sea story" },
	{ 46 , "Brit lit" },
	{ 47 , "Children's literature" },
	{ 48 , "Young-adult fiction" },
	{ 49 , "Class S" },
	{ 50 , "Light novel" },
	{ 51 , "Comic novel" },
	{ 52 , "Black comedy" },
	{ 53 , "Parody" },
	{ 54 , "Romantic comedy" },
	{ 55 , "Political satire" },
	{ 56 , "Education fiction" },
	{ 57 , "Campus novel" },
	{ 58 , "Campus murder mystery" },
	{ 59 , "School story" },
	{ 60 , "Varsity novel" },
	{ 61 , "Historical fiction" },
	{ 62 , "Historical romance" },
	{ 63 , "Metahistorical romance" }
};


/*Function to insert values into the catalog DB */
PRVFUNC void PCDB_Insert_Tag_Catalog_Values(void)
{
	int test_case_id=0;
	
	for(test_case_id=0;test_case_id<XCAT_MAX_TEST_CASES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_SetPartialTagRecordEntry(
                                &(gXcatTestTagStruct[test_case_id]));
	}
    
}


/*Function to delete values from the catalog and tag  DB */
PRVFUNC void PCDB_Delete_Tag_Catalog_Values(void)
{
	int test_case_id=0;
	XCHAR stmt_buf[512];
	
	for(test_case_id=0;test_case_id<XCAT_MAX_TEST_CASES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_RemoveEntry(
                                gXcatTestTagStruct[test_case_id].prog_id);
	}
    sprintf (stmt_buf, "delete from pvr_tbl");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	sprintf (stmt_buf, "delete from transcode_tbl");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	sprintf (stmt_buf, "delete from tag_table");
	DBENGINE_API_Exec(PCDBDb.dbHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);
	sprintf (stmt_buf, "delete from tag");
	DBENGINE_API_Exec(PCDB_XTagHandle, (const char*)stmt_buf,
                                NULL, NULL, NULL);

}


/*Function to insert values into the tag DB */
PRVFUNC void PCDB_Insert_Tag_Values()
{
	int itr = 0;
	char stmt_buf[4000];
	XSTATUS stat = XSTATUS_OK;

	for(itr = 0;itr < 64; itr++)
	{
		sprintf(stmt_buf,"insert or replace into tag ( \n"
			    "E_XTAG_PROP_AUTO_ID, \n"
				"E_XTAG_PROP_TAGNAME)    values (  \n"
				"%d , \"%s\");",
				tag_list[itr].tag_handle,tag_list[itr].tag_name);
		stat = exec_stmt_tag(stmt_buf);	
		if (stat != X_OK)	{
			printf("%s\n",stmt_buf);
		}
	}
}


PRVFUNC int PCDB_Test_Tagging_SuitInit(void)
{
	PCDB_Insert_Tag_Catalog_Values();
	PCDB_Insert_Tag_Values();
	return 0;

}


PRVFUNC int PCDB_Test_Tagging_SuitClean(void)
{
	PCDB_Delete_Tag_Catalog_Values();
	return 0;
}


/* Test Case 1:	To populate the tag entries	 */
PUBFUNC void PCDBTest_TestCaseTag1(void)	
{
	XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag1")

    XCHAR           stmt_buffer[PCDB_DB_UPDATE_STMT_LEN];
	XULONG*	        preparedStatement   = NULL;
	XSTATUS         status              = X_ERROR;
	XULONG			queryLen			= 0;
	XULONG			record_count    	= 0;
	XULONG			tag_count			= 0;
	XBOOL is_test_success = XFALSE;

	PCDB_PopulatePvrDatabase();
	PCDB_PopulateTagTable();
	/* get the count of record entries */
	queryLen = sprintf(stmt_buffer,"select count(*) from pvr_tbl;");
	status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepDBStmt(preparedStatement);
	status = PCDB_ReadColumnInt(preparedStatement, 
							0, 
							(XULONG*)&record_count);
    status = PCDB_ResetDBStmt(preparedStatement);
    status = PCDB_DB_Finalize(preparedStatement);

	/* get the count of transcode entries */
	queryLen = sprintf(stmt_buffer,"select count(*) from tag_table;");
	status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepDBStmt(preparedStatement);
	status = PCDB_ReadColumnInt(preparedStatement, 
							0, 
							(XULONG*)&tag_count);
    status = PCDB_ResetDBStmt(preparedStatement);
    status = PCDB_DB_Finalize(preparedStatement);

	if( (11 == record_count) && (64 == tag_count))
		is_test_success = XTRUE;
	else
	{
		printf("Populating the DB test failed\n");
	}

	CU_ASSERT(is_test_success);
	printf("test_struct.bIsTestSuccess = %u \n",is_test_success);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");

}


/* Test Case 2:	To get the list of tags by passing an empty string */
PUBFUNC void PCDBTest_TestCaseTag2(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag2")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag2");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag->data.string_data.string_type= PCDB_STRING_TYPE_SYSTEM_STRING;
	PCDB_Utils_CreateSystemString(SYSTEMSTRING_NULL_HANDLE, (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
								(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &(test_struct.pSearchParam->pParam_bag->data.string_data.string.system_string),64);
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results(&test_struct,2);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");

}

/* Test Case 3:	To get the list of tags by passing a partial string */
PUBFUNC void PCDBTest_TestCaseTag3(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag3")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag3");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag->data.string_data.string_type= PCDB_STRING_TYPE_SYSTEM_STRING;
	PCDB_Utils_CreateSystemString("MY", (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
								(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &(test_struct.pSearchParam->pParam_bag->data.string_data.string.system_string),64);
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results(&test_struct,3);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");

}

/* Test Case 4:	To get the list of tags by passing a full string */
PUBFUNC void PCDBTest_TestCaseTag4(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag4")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag4");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag->data.string_data.string_type= PCDB_STRING_TYPE_SYSTEM_STRING;
	PCDB_Utils_CreateSystemString("Epic", (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
								(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &(test_struct.pSearchParam->pParam_bag->data.string_data.string.system_string),64);
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results(&test_struct,4);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");

}

/* Test Case 5:	To filter events associated with a particular tag ( one event associated with one tag) */
PUBFUNC void PCDBTest_TestCaseTag5(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag5")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag5");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator			 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator			 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type				 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag[1].data.string_data.string_type= PCDB_STRING_TYPE_SYSTEM_STRING;
	PCDB_Utils_CreateSystemString("ACTION", (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
								(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &(test_struct.pSearchParam->pParam_bag[1].data.string_data.string.system_string),64);
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results_Search(&test_struct,0);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");

}

/* Test Case 6:	To filter events associated with a particular tag ( multiple tagging) */
PUBFUNC void PCDBTest_TestCaseTag6(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag6")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag6");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator			 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator			 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type				 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag[1].data.string_data.string_type= PCDB_STRING_TYPE_SYSTEM_STRING;
	PCDB_Utils_CreateSystemString("Textbook", (PCDB_STRING_ENCODING)GSA_ENCODING_UTF8, 
								(PCDB_STRING_LANGUAGE)GSA_SEARCH_ISO639_ENGLISH, &(test_struct.pSearchParam->pParam_bag[1].data.string_data.string.system_string),64);
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results_Search(&test_struct,1);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");

}


/* Test Case 7:	To get the list of tags by passing an empty string (plain string) */
PUBFUNC void PCDBTest_TestCaseTag7(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag7")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag7");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag->data.string_data.string_type= PCDB_STRING_TYPE_PLAIN_STRING;
	test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.string_len = 1;
	test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.pString = PCDB_Malloc(1 * sizeof(XUCHAR));
	test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.pString[0] = '\0';
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results(&test_struct,7);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");

}

/* Test Case 8:	To get the list of tags by passing a partial string (plain string) */
PUBFUNC void PCDBTest_TestCaseTag8(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag8")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag8");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag->data.string_data.string_type= PCDB_STRING_TYPE_PLAIN_STRING;
	test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.pString = PCDB_Malloc(5 * sizeof(XUCHAR));
	test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.string_len = 2;
	strncpy(test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.pString,"MY",2);
	test_struct.pSearchParam->pParam_bag->data.string_data.string.plain_string.pString[2] = '\0';
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results(&test_struct,8);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 8");

}


/* Test Case 9:	To filter events associated with a particular tag ( one event associated with one tag) (plain string) */
PUBFUNC void PCDBTest_TestCaseTag9(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag9")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseTag9");

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 0;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator			 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator			 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type				 = PCDB_PARAM_TYPE_USER_TAG_NAME;	
	test_struct.pSearchParam->pParam_bag[1].data.string_data.string_type= PCDB_STRING_TYPE_PLAIN_STRING;
	test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString = PCDB_Malloc(7 * sizeof(XUCHAR));
	test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.string_len = 6;
	strncpy(test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString,"ACTION",6);
	test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString[6] = '\0';	
	stat =  PCDB_Test_start_sort(&test_struct);	
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Validate_TAG_Results_Search(&test_struct,2);

//    CU_ASSERT(test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	CU_ASSERT(test_struct.bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 9");

}

/* Test Case 10: To test the tag updates */
PUBFUNC void PCDBTest_TestCaseTag10(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseTag10")

	XBOOL is_test_success = XFALSE;
	XBOOL is_update_success = XFALSE;
    XSTATUS status = XSTATUS_ERROR;
	XCLIENT_notifyParams cunit_test_paylod;
	XULONG*	        preparedStatement   = NULL;
	XULONG			queryLen			= 0;
	XULONG			count = 100;
	XCHAR           stmt_buffer[PCDB_DB_UPDATE_STMT_LEN];
	
	/* Delete an tag with handle 63 */
	cunit_test_paylod.reason = E_XTAG_NOTIFY_DELETE;
	cunit_test_paylod.identifier = 63;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	X_NDS_OS_Time_Delay(2000);

	/* check whether the tag is deleted */
	queryLen = sprintf(stmt_buffer,"select * from tag_table where tagHdl = %d;",63);
	status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepDBStmt(preparedStatement);
	if(XSTATUS_PCDB_DB_DONE == status)
	{
		status = PCDB_ResetDBStmt(preparedStatement);
	    status = PCDB_DB_Finalize(preparedStatement);

		/* Add a tag with handle with 63 */
		cunit_test_paylod.reason = E_XTAG_NOTIFY_ADDED;
		cunit_test_paylod.identifier = 63;
		if(NULL != (void*)pcdbClientID)                {
			pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
		}
		X_NDS_OS_Time_Delay(2000);
		/* check whether the tag is added */
		queryLen = sprintf(stmt_buffer,"select * from tag_table where tagHdl = %d;",63);
		status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
											queryLen, &preparedStatement, (void*) 0);
		status = PCDB_StepDBStmt(preparedStatement);
		if(XSTATUS_PCDB_DB_ROW_FETCHED == status)
		{
			status = PCDB_ResetDBStmt(preparedStatement);
			status = PCDB_DB_Finalize(preparedStatement);
			is_test_success = XTRUE;
		}
		else
		{
			printf("Add notification for tag handle 63 failed\n");
			status = PCDB_ResetDBStmt(preparedStatement);
			status = PCDB_DB_Finalize(preparedStatement);
		}
		
	}
	else
	{
		printf("Delete notification for tag handle 63 failed\n");
		status = PCDB_ResetDBStmt(preparedStatement);
	    status = PCDB_DB_Finalize(preparedStatement);
	}

	/* Delete an tag with handle 63 */
	cunit_test_paylod.reason = E_XTAG_NOTIFY_DELETE;
	cunit_test_paylod.identifier = 63;
	if(NULL != (void*)pcdbClientID)                {
		pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
	}
	X_NDS_OS_Time_Delay(2000);

	/* check whether the tag is deleted */
	queryLen = sprintf(stmt_buffer,"select * from tag_table where tagHdl = %d;",63);
	status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepDBStmt(preparedStatement);
	if(XSTATUS_PCDB_DB_DONE == status)
	{
		status = PCDB_ResetDBStmt(preparedStatement);
	    status = PCDB_DB_Finalize(preparedStatement);

		/* Update a tag with handle with 63 */
		cunit_test_paylod.reason = E_XTAG_NOTIFY_PROP_UPDATED;
		cunit_test_paylod.identifier = 63;
		if(NULL != (void*)pcdbClientID)                {
			pcdb_notify_Func(pcdbClientID, &(cunit_test_paylod));
		}
		X_NDS_OS_Time_Delay(2000);
		/* check whether the tag is updated */
		queryLen = sprintf(stmt_buffer,"select * from tag_table where tagHdl = %d;",63);
		status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
											queryLen, &preparedStatement, (void*) 0);
		status = PCDB_StepDBStmt(preparedStatement);
		if(XSTATUS_PCDB_DB_ROW_FETCHED == status)
		{
			status = PCDB_ResetDBStmt(preparedStatement);
			status = PCDB_DB_Finalize(preparedStatement);
			is_update_success = XTRUE;
			is_test_success = (is_test_success && is_update_success); 
			is_update_success = XFALSE;
		}
		else
		{
			printf("Update notification for tag handle 63 failed\n");
			status = PCDB_ResetDBStmt(preparedStatement);
			status = PCDB_DB_Finalize(preparedStatement);
			is_test_success = XFALSE;
		}
		
	}
	else
	{
		printf("Delete notification for tag handle 63 failed\n");
		status = PCDB_ResetDBStmt(preparedStatement);
	    status = PCDB_DB_Finalize(preparedStatement);
	}


	/* Ensure there are no updates present in the update DB with tag handle 63 */
	queryLen = sprintf(stmt_buffer,"select count(*) from ctlgtblupdate where progId = 63;");
	status = PCDB_PrepareUpdateDBStmt(PCDBUpdateDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
	status = PCDB_StepUpdateDBStmt(preparedStatement);
	status = PCDB_ReadColumnUpdateInt(preparedStatement, 
							0, 
							(XULONG*)&count);
	if(count == 0)
	{
		is_update_success = XTRUE;
		is_test_success = (is_test_success && is_update_success); 
	}
	else
	{
		is_test_success = XFALSE;
		printf("Tag updates are not deleted from the update DB , which is  a problem \n");
	}
    status = PCDB_ResetUpdateDBStmt(preparedStatement);
    status = PCDB_UpdateDB_Finalize(preparedStatement);

	CU_ASSERT(is_test_success);
	printf("test_struct.bIsTestSuccess = %u \n",is_test_success);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 10");

}
#endif
#endif