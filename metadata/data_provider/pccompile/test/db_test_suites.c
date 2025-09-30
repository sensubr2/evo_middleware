#include "db_test_internal.h"

DBC_CLIENT_HANDLE g_db_test_client_handle = DP_API_INVALID_HANDLE;

static int suite_init_func_dummy()
{
    return 0;
}

static int suite_cleanup_func_dummy()
{
    return 0;
}

static int suite_bookmark_init(void)
{
    DBB_Init();
    return 0;
}

static int suite_bookmark_term(void)
{
    return 0;
}

#ifndef BOOKMARK_DB_TEST

static int suite_init_func_dp_init(void)
{
    return(!SYSTEM_STATUS_IS_OK(DP_API_Init()));
    return 0;
}

static int suite_cleanup_func_dp_term(void)
{
    return(!SYSTEM_STATUS_IS_OK(DP_API_Term()));
}

static int suite_od_pvr_01_init(void)
{
    system("rm -fr pvr.db");
    return 0;
}

static int suite_od_pvr_01_term(void)
{
    return 0;
}

/* Suite 01: Covering basic component intialize & term */
CU_ErrorCode DB_CUNIT_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Initialize DP", Test_01_01_DP_Init},
        {"02 - Re-Initialize DP", Test_01_02_DP_Init_Again},
        {"03 - Terminate DP", Test_01_03_DP_Term},
        {"04 - Re-Terminate DP", Test_01_04_DP_Term_Again},
        {"05 - Register client with DB", Test_01_05_DP_CreateClient},
        {"06 - Check maximum client support", Test_01_06_DP_MaxCreateClient},
        {"07 - Check event aquire, release lock", Test_01_07_DP_CheckEventLocks},
        {"08 - Check packer native get statement", Test_01_08_DP_CheckPKNGetStatement},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"01 - Test DB_CUNIT_Suite1()", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}


/* Suite 02: Covering basic service listing use-cases */
CU_ErrorCode DB_CUNIT_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Basic Service Population from BAT", Test_02_01_DBS_BasicPopulation},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"02 - Test Service Population from DVB", suite_init_func_dp_init, suite_cleanup_func_dp_term, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 03: Covering basic service listing from CMDC use-cases */
CU_ErrorCode DB_CUNIT_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Basic Service Population from CMDC", Test_03_01_DBS_BasicPopulation},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"03 - Test Service Population from CMDC", suite_init_func_dp_init, suite_cleanup_func_dp_term, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 04: OD PVR content Retrival */
CU_ErrorCode DB_CUNIT_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Basic OD Population from PVR", Test_04_01_DBS_BasicPopulation},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"04 - Test OD Population from PVR", suite_od_pvr_01_init, suite_od_pvr_01_term, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 4;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

#else
/* Suite 05: DB bookmark */
CU_ErrorCode DB_CUNIT_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    CU_TestInfo test_info[] = {
        {"bookmark test insert success", Test_insert_bookmark},
        {"bookmark test delete success", Test_delete_bookmark}, 
        CU_TEST_INFO_NULL
    };
    CU_SuiteInfo suite[] = {
        {"05 - Test Bookmark", suite_bookmark_init, suite_bookmark_term, test_info},
        CU_SUITE_INFO_NULL
    };
    error = CU_register_suites(suite);
    suite_num = 5;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);
    return error;
}

/* Suite 06: bookmark native packer */
CU_ErrorCode PKNB_CUNIT_Suite(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    return_status = PKNB_Init();
    CU_TestInfo test_info[] = {
        {"bookmark packer test get last bookmark id for program", Test_GetLastBookmarkIdForProgram},
        {"bookmark packer test get bookmark info", test_get_book_info},
        {"bookmark packer test get bookamrk count", Testbookmark_count},
        CU_TEST_INFO_NULL
    };
    CU_SuiteInfo suite[] = {
        {"06 - Test Bookmark packer native", suite_bookmark_init, suite_bookmark_term, test_info},
        CU_SUITE_INFO_NULL
    };
    error = CU_register_suites(suite);
    suite_num = 6;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);
    return error;
}
#endif
