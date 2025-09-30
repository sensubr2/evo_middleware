#include "db_test_internal.h"

static int init_dpa_test_suite()
{
    return 0;
}

static int clean_dpa_test_suite()
{
    return 0;
}

CU_TestInfo svc_lst_test_suite[] = {
    {"01 - Service List - Null Query (Full Service List)", Test_01_01_DPA},
    {"02 - Service List - Services with count=10", Test_01_02_DPA},
    {"03 - Service List - Services with Valid Locator", Test_01_03_DPA},
    {"04 - Service List - Services with Invalid Locator", Test_01_04_DPA},
    {"05 - Service List - Services with Valid Locator in backward direction", Test_01_05_DPA},
    {"06 - Service List - Services with Valid Locator in forward direction", Test_01_06_DPA},
    {"07 - Service List - Services with filter type 1", Test_01_07_DPA},
    {"08 - Service List - Services with Search By Name-Euro[Anywhere in middle]", Test_01_08_DPA},
    {"09 - Service List - Services with Search By Name-Euro[Start with given name]", Test_01_09_DPA},
    {"10 - Service List - Services with Search By Description-Euro[Anywhere in middle]", Test_01_10_DPA},
    {"11 - Service List - Services with ServiceList=dvb://AC.2.190", Test_01_11_DPA},
    {"12 - Service List - Services with Count with SkipIndex-1", Test_01_12_DPA},
    {"13 - Service List(static query) - Services with region and genre filter", Test_01_13_DPA},
    {"14 - Service List(static query) - Services with region and type and genre filter", Test_01_14_DPA},
    {"15 - Service List(dynamic query) - Services with region and 2 type filters", Test_01_15_DPA},
    {"16 - Service List(dynamic query) - Services with region and 2 genre filters", Test_01_16_DPA},

    CU_TEST_INFO_NULL
};

CU_TestInfo cnt_lst_test_suite[] = {
    {"01 - Content List - Null Query (Invalid Parameter)", Test_02_01_DPA},
    {"02 - Content List - with valid region (list of events for all services)", Test_02_02_DPA},
    {"03 - Content List - with valid region and Service List (list of events for given service/s)", Test_02_03_DPA},
    {"04 - Content List - with valid region and serviceList and broadCastDateTime", Test_02_04_DPA},
    {"05 - Content List - with valid region and broadCastDateTime", Test_02_05_DPA},
    {"06 - Content List - with valid region and serviceList and broadCastDateTime and locator", Test_02_06_DPA},
    {"07 - Content List - with only locator without parent parameters", Test_02_07_DPA},
    {"08 - Content List - with valid region,serviceList,broadCastDateTime and invalid skipIndex without locator", Test_02_08_DPA},
    {"09 - Content List - with valid region,serviceList,broadCastDateTime,locator and count", Test_02_09_DPA},
    {"10 - Content Detail - with valid content_id", Test_02_10_DPA},
    {"11 - Content Detail - with comma seperated multiple content_id", Test_02_11_DPA},
    {"12 - Content List - with valid region,serviceList,broadCastDateTime,locator and skipIndex", Test_02_12_DPA},
    {"13 - Content List - with valid region,serviceList,broadCastDateTime,locator,skipIndex and count", Test_02_13_DPA},
    CU_TEST_INFO_NULL
};

CU_TestInfo svc_sch_lst_test_suite[] = {
    {"01 - schedule List - Null Query (Invalid Parameter)", Test_03_01_DPA},
    {"02 - schedule List - No grid window (Invalid Parameter)", Test_03_02_DPA},
    {"03 - schedule List - with valid serviceList and count (list of events and services for given service/s)", Test_03_03_DPA},
    {"04 - schedule List - with valid filter and count (list of events and services based on filetrer)", Test_03_04_DPA},
    CU_TEST_INFO_NULL
};

CU_TestInfo pps_lst_test_suite[] = {
    {"01 - pps located prog info - prog not available in catalog", Test_04_01_DPA},
    {"02 - pps located prog info - located rec prog property validation", Test_04_02_DPA},
    {"03 - pps located prog info - located PDL prog property validation", Test_04_03_DPA},
    {"04 - pps located prog info - located reminder prog property validation", Test_04_04_DPA},
    {"05 - pps get request - GET {root}/catalog", Test_04_05_DPA},
    {"06 - pps get request - GET {root}/reminders", Test_04_06_DPA},
    {"07 - pps get request - GET {root}/pdl", Test_04_07_DPA},
    {"08 - pps get request - invalid request GET {root}?filter:type=PDL", Test_04_08_DPA},
    {"09 - pps get request - GET {root}/catalog?filter:type=PDL", Test_04_09_DPA},
    {"10 - pps get request - GET {root}/catalog?filter:state=RECORDING", Test_04_10_DPA},
    {"11 - pps post request",Test_05_01_PPS},
    {"12 - pps Delete request for remind and recorded event",Test_05_02_PPS},
    {"13 - pps series delete bookings retain recording and signup",Test_05_03_PPS},
    {"14 - pps sereis delete recording retain booking and signup",Test_05_04_PPS},
    {"15 - pps series delete booking and recording retain signup",Test_05_05_PPS},
    {"16 - pps series delete booking, recording and signup",Test_05_06_PPS},
    CU_TEST_INFO_NULL
};


CU_SuiteInfo * get_svc_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Service List]", init_dpa_test_suite, clean_dpa_test_suite, svc_lst_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo * get_cnt_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Content List]", init_dpa_test_suite, clean_dpa_test_suite, cnt_lst_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo * get_svc_sch_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Schedule List]", init_dpa_test_suite, clean_dpa_test_suite, svc_sch_lst_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo * get_pps_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[PPS List]", init_dpa_test_suite, clean_dpa_test_suite, pps_lst_test_suite};
    return &this_suit_info;
}


