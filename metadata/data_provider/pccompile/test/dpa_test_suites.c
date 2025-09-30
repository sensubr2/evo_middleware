#include "db_test_internal.h"

DBC_CLIENT_HANDLE g_dpa_test_client_handle = DP_API_INVALID_HANDLE;

static int suite_init_func_dummy()
{
    return 0;
}

static int suite_cleanup_func_dummy()
{
    return 0;
}

static int suite_init_func_dpa_init(void)
{
    return 0;
}

static int suite_cleanup_func_dp_term(void)
{
    return 0;
}

/* Suite 01: Service List API */
CU_ErrorCode DPA_CUNIT_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Service List - Null Query (Full Service List)", Test_01_01_DPA},
        {"02 - Service List - Services with count=10", Test_01_02_DPA},
        {"03 - Service List - Services with Valid Locator", Test_01_03_DPA},
        {"04 - Service List - Services with Invalid Locator", Test_01_04_DPA},
        {"05 - Service List - Services with Valid Locator in backward direction", Test_01_05_DPA},
        {"06 - Service List - Services with Valid Locator in forward direction", Test_01_06_DPA},
        {"07 - Service List - Services with filter type 1", Test_01_07_DPA}, 
        {"08 - Service List - Services with Filter Adult true", Test_01_08_DPA}, 
        {"09 - Service List - Services with Filter Adult false", Test_01_09_DPA},
        {"10 - Service List - Services with IsPlayable", Test_01_10_DPA},
        {"11 - Service List - Services with Search By Name-Euro[Anywhere in middle]", Test_01_11_DPA},
        {"12 - Service List - Services with Search By Name-Euro[Start with given name]", Test_01_12_DPA},
        {"13 - Service List - Services with Search By Description-Euro[Anywhere in middle]", Test_01_13_DPA},
        {"14 - Service List - Services with Search By Description-Euro[Start with given description]", Test_01_14_DPA},
        {"15 - Service List - Services with Search By Default i.e,Name-Euro[Start with given name]", Test_01_15_DPA},
        {"16 - Service List - Services with Search By Default i.e,Name-Euro[Anywhere in middle]", Test_01_16_DPA}, 
        {"17 - Service List - Services with ServiceList=dvb://AC.2.190", Test_01_17_DPA}, 
        {"18 - Service List - Services with Sort by LCN[ASC]", Test_01_18_DPA},
        {"19 - Service List - Services with Sort by LCN[DESC]", Test_01_19_DPA},
        {"20 - Service List - Services with Count with SkipIndex-1", Test_01_20_DPA},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"01 - Service List API", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 02: Content List API */
CU_ErrorCode DPA_CUNIT_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Content List - Null Query (Full Content List)", Test_02_01_DPA},
        {"02 - Content List - Query is count=10", Test_02_02_DPA},
        {"03 - Content List - Query is count=10 and Valid Locator", Test_02_03_DPA},
        {"04 - Content List - Query is count=10 and Invalid Locator", Test_02_04_DPA},
        {"05 - Content List - Query is count=10 and Valid Locator in backward direction", Test_02_05_DPA},
        {"06 - Content List - Query is count=10 and Valid Locator in backward direction with crossover condition", Test_02_06_DPA},
        {"07 - Content List - Query is count=10 and Sort the contents according to time", Test_02_07_DPA},
        {"08 - Content List - Query is count=10 and filter by genre and skipindex", Test_02_08_DPA},
        {"09 - Content List - Query is count=10 and filter by deliverytype", Test_02_09_DPA},
        {"10 - Content List - Query is count=10 and filter by serviceId", Test_02_10_DPA},
        {"11 - Content List - Query is count=10 and filter by parentalrating", Test_02_11_DPA},
        {"12 - Content List - Query is count=10 with corousel false and f/w direction", Test_02_12_DPA},
        {"13 - Content List - Query is count=10 with corousel true and f/w direction", Test_02_13_DPA},
        {"14 - Content List - Query is count=10 with corousel true and b/w direction", Test_02_14_DPA},
        {"15 - Content List - Filter the results for particular service", Test_02_15_DPA},
        {"16 - Content List - Filter the results by serach criteria", Test_02_16_DPA},
        {"17 - Content List - Filter the results by tariff type pay", Test_02_17_DPA},
        {"18 - Content List - Filter the results by tariff type free", Test_02_18_DPA},
        {"19 - Content List - Filter the results by lang and region", Test_02_19_DPA},
        {"20 - Content List - Filter the results by count and region", Test_02_20_DPA},
        {"21 - Content List - Filter the results by count,region,lang and sorting", Test_02_21_DPA},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"02 - Content List API", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 03: Content Facet Test cases*/
CU_ErrorCode DPA_CUNIT_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Content Facet - Only Content Info", Test_03_01_DPA},
        {"02 - Content Facet - Only Facet info for Broadcast Time", Test_03_02_DPA},
        {"03 - Content Facet - Facet for Broadcast Time and Content Info", Test_03_03_DPA},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"03 - Content Facet", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 04: bookmark json pps Test cases*/
CU_ErrorCode DPA_CUNIT_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - get details of single bookmark", Test_04_01_bookmark},
        {"02 - get details of list of bookmarks with out content Id and user type", Test_04_02_bookmark},
        {"03 - get details of list of bookmarks with out content Id but with user type", Test_04_03_bookmark},
        {"04 - get details of list of bookmarks with content Id but with out user type", Test_04_04_bookmark},
        {"05 - get details of list of bookmarks with content Id and user type", Test_04_05_bookmark},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"04 - bookmark[RCE]", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 05: DPA PPS Test Cases*/
CU_ErrorCode DPA_CUNIT_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - get complete pps catalog", Test_05_01_DPA},
        {"02 - get list of recorded items", Test_05_02_DPA},
        {"03 - get list of booked items", Test_05_03_DPA},
        {"04 - get list of booked items in sorted order", Test_05_04_DPA},
        {"05 - get list of booked items in sorted order with facetSort option", Test_05_05_DPA},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"05 - PPS Queries", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

/* Suite 06: Service Recommendations API */
CU_ErrorCode DPA_CUNIT_Suite6(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_info[] = {
        {"01 - Recommend List - Query with Valid Panel Id", Test_06_01_DPA},
        {"02 - Recommend List - Query with Invalid Params", Test_06_02_DPA},
        {"03 - Recommend List - Query without region id", Test_06_03_DPA},
        {"04 - Recommend List - Query with count=40", Test_06_04_DPA},
        {"05 - Recommend List - Query with default count", Test_06_05_DPA},
        {"06 - Recommend List - Callback fun is NULL", Test_06_06_DPA},
        {"07 - Recommend List - User Data is NULL", Test_06_07_DPA},
        CU_TEST_INFO_NULL
    };

    CU_SuiteInfo suite[] = {
        {"06 - Service Recommend API", suite_init_func_dummy, suite_cleanup_func_dummy, test_info},
        CU_SUITE_INFO_NULL
    };

    error = CU_register_suites(suite);
    suite_num = 1;
    CUNIT_DSA_SUITE_REGISTER(cunit_suite_no, suite_num);
    DSA_Set_Result_Format(cunit_suite_no);

    return error;
}

