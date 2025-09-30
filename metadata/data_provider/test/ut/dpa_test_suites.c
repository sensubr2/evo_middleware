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
    /* Test cases added for US8502(multiple DB prepare starements)
       21 - 25 all service static queries and
       26 - 27 dynamic queries */
    {"21 - Service List(static query) - Services with region=25264", Test_01_21_DPA},
    {"22 - Service List(static query) - Services with region and genre filter", Test_01_22_DPA},
    {"23 - Service List(static query) - Services with region and type filter", Test_01_23_DPA},
    {"24 - Service List(static query) - Services with region and type and genre filter", Test_01_24_DPA},
    {"25 - Service List(static query) - Services with region and single serviceList", Test_01_25_DPA},
    {"26 - Service List(dynamic query) - Services with region and 2 type filters", Test_01_26_DPA},
    {"27 - Service List(dynamic query) - Services with region and 2 genre filters", Test_01_27_DPA},

    /* DP Service 3rd party services Packer Test Cases */
    {"28 - Service List(static query) - Services with region, count and 3rd party services filter[FALSE] ", Test_01_28_DPA},
    {"29 - Service List(static query) - Services with region, count and 3rd party services filter[TRUE] ", Test_01_29_DPA},
    {"30 - Service List(static query) - Services with region, count and 3rd party services filter mis-spelled", Test_01_30_DPA},
    {"31 - Service List(static query) - Services with region, count and 3rd party services filter invalid value ", Test_01_31_DPA},
    {"32 - Service List(dynamic query) - Services with region, count and 3rd party services[TRUE] and type filter ", Test_01_32_DPA},

    CU_TEST_INFO_NULL
};


CU_SuiteInfo * get_svc_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Service List]", init_dpa_test_suite, clean_dpa_test_suite, svc_lst_test_suite};
    return &this_suit_info;
}

CU_TestInfo cnt_lst_test_suite[] = {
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
    /* Test cases added for US8502(multiple DB prepare starements)
       22,23 content static queries and
       24 content dynamic query */
    {"22 - Content List(static query) - Filter the results by region and single servicelist", Test_02_22_DPA},
    {"23 - Content List(static query) - Filter the results by region and multiple servicelist", Test_02_23_DPA},
    {"24 - Content List(dynamic query) - Filter the results by region servicelist and genre", Test_02_24_DPA},

    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_cnt_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Content List]", init_dpa_test_suite, clean_dpa_test_suite, cnt_lst_test_suite};
    return &this_suit_info;
}

CU_TestInfo cnt_facet_test_suite[] = {
    {"01 - Content Facet - Only Content Info", Test_03_01_DPA},
    {"02 - Content Facet - Only Facet info for Broadcast Time", Test_03_02_DPA},
    {"03 - Content Facet - Facet for Broadcast Time and Content Info", Test_03_03_DPA},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_cnt_facet_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Content Facet]", init_dpa_test_suite, clean_dpa_test_suite, cnt_facet_test_suite};
    return &this_suit_info;
}

#ifdef ENABLE_RCE_SUPPORT
CU_TestInfo book_mark_test_suite[] = {
    {"01 - get details of single bookmark", Test_04_01_bookmark},
    {"02 - get details of list of bookmarks with out content Id and user type", Test_04_02_bookmark},
    {"03 - get details of list of bookmarks with out content Id but with user type", Test_04_03_bookmark},
    {"04 - get details of list of bookmarks with content Id but with out user type", Test_04_04_bookmark},
    {"05 - get details of list of bookmarks with content Id and user type", Test_04_05_bookmark},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_book_mark_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Book Mark]", init_dpa_test_suite, clean_dpa_test_suite, book_mark_test_suite};
    return &this_suit_info;
}
#endif

CU_TestInfo pps_api_test_suite[] = {
    {"00 - Invalid and valid data validation for catalog", Test_05_00_DPA},
    {"01 - get complete pps catalog", Test_05_01_DPA},
    {"02 - get list of recorded items", Test_05_02_DPA},
    {"03 - get list of booked items", Test_05_03_DPA},
    {"04 - get list of booked items in sorted order", Test_05_04_DPA},
    {"05 - get list of booked items in sorted order with facetSort option", Test_05_05_DPA},
    {"06 - get list of recording/recorded items", Test_05_06_DPA},
    {"07 - get list of reminder items", Test_05_07_DPA},
    {"08 - get list of booking items", Test_05_08_DPA},
    {"09 - get booking list for invalid path(booking)", Test_05_09_DPA},
    {"10 - get booking list for invalid path(household)", Test_05_10_DPA},
    {"11 - get booking list for invalid path(pp)", Test_05_11_DPA},
    {"12 - get reminder list for invalid path(reminder)", Test_05_12_DPA},
    {"13 - get reminder list for invalid path(household)", Test_05_13_DPA},
    {"14 - get reminder list for invalid path(pp)", Test_05_14_DPA},
    {"15 - get recordings list for invalid path(recordings)", Test_05_15_DPA},
    {"16 - get recordings list for invalid path(household)", Test_05_16_DPA},
    {"17 - get recordings list for invalid path(pp)", Test_05_17_DPA},
    {"18 - get catalog for linear recordings", Test_05_18_DPA},
    {"19 - get catalog for active reminders", Test_05_19_DPA},
    {"20 - get list of bookings with valid filter contentId", Test_05_20_DPA},
    {"21 - get list of bookings with invalid filter contentId (cntId)", Test_05_21_DPA},
    {"22 - get list of bookings with valid filter scheduleInstance", Test_05_22_DPA},
    {"23 - get list of bookings with invalid filter scheduleInstance (schInstance)", Test_05_23_DPA},
    {"24 - get list of reminders with valid filter genre (single)", Test_05_24_DPA},
    {"25 - get list of reminders with valid filter genre with subgenre(single)", Test_05_25_DPA},
    {"26 - get list of reminders with valid filter genre (multiple)", Test_05_26_DPA},
    {"27 - get list of reminders with invalid filter genre (single) - gnr", Test_05_27_DPA},
    {"28 - get list of reminders with valid filter genre (single)", Test_05_28_DPA},
    {"29 - get list of reminders with invalid filter genre (single) - no value", Test_05_29_DPA},
    {"30 - get list of reminders with invalid filter genre (single) - no value", Test_05_30_DPA},
    {"31 - get list of recordings with valid filter series (single)", Test_05_31_DPA},
    {"32 - get list of recordings with valid filter series (multiple)", Test_05_32_DPA},
    {"33 - get list of recordings with invalid filter series", Test_05_33_DPA},
    {"34 - get list of recordings with invalid filter series - srs", Test_05_34_DPA},
    {"35 - get list of bookings with valid filter played - true", Test_05_35_DPA},
    {"36 - get list of bookings with valid filter played - false", Test_05_36_DPA},
    {"37 - get list of bookings with invalid filter played - pld", Test_05_37_DPA},
    {"38 - get list of catalog items using catalog path and valid sort option - startTime (forward)", Test_05_38_DPA},
    {"39 - get list of catalog items using catalog path and valid sort option - startTime (reverse)", Test_05_39_DPA},
    {"40 - get list of bookings with valid sort option - created (forward)", Test_05_40_DPA},
    {"41 - get list of bookings with valid sort option - created (reverse)", Test_05_41_DPA},
    {"42 - get list of catalog items using catalog path and valid sort option - title (forward)", Test_05_42_DPA},
    {"43 - get list of catalog items using catalog path and valid sort option - title (reverse)", Test_05_43_DPA},
    {"44 - get list of recordings with valid sort option - lastPlayed (forward)", Test_05_44_DPA},
    {"45 - get list of recordings with valid sort option - lastPlayed (reverse)", Test_05_45_DPA},
    {"46 - get list of reminders with valid sort option - endAvailability (forward)", Test_05_46_DPA},
    {"47 - get list of reminders with valid sort option - endAvailability (reverse)", Test_05_47_DPA},
    {"48 - get list of reminders with valid sort option - genre (forward)", Test_05_48_DPA},
    {"49 - get list of reminders with valid sort option - genre (reverse)", Test_05_49_DPA},
    {"50 - get list of recordings with valid sort option - expiration (forward)", Test_05_50_DPA},
    {"51 - get list of recordings with valid sort option - expiration (reverse)", Test_05_51_DPA},
    {"52 - get list of catalog items using catalog path and valid sort option - multiple", Test_05_52_DPA},
    {"53 - get list of bookings with valid sort option - multiple", Test_05_53_DPA},
    {"54 - get list of recordings with valid sort option - multiple", Test_05_54_DPA},
    {"55 - get list of reminders with valid sort option - multiple", Test_05_55_DPA},
    {"56 - get list of catalog items using catalog path and invalid sort option - srt=startTime", Test_05_56_DPA},
    {"57 - get list of reminders with invalid sort option - sort=strTime", Test_05_57_DPA},
    {"58 - Get Viewed properties of catalog Item", Test_05_58_DPA},
    {"59 - Get Viewed properties of catalog Item without userprofile id", Test_05_59_DPA},
    {"60 - Get Catalog Query with filter state as FAILED", Test_05_60_DPA},
    {"61 - Get Catalog Query with filter type as Recording and state as FAILED", Test_05_61_DPA},
    {"62 - Get Catalog Query with filter type as Recording and state as WRONG_FAILED", Test_05_62_DPA},
    {"63 - Get recurrence info", Test_05_63_DPA},
    {"64 - Get recurrence info with invalid recurrence keyword", Test_05_64_DPA},
    {"65 - Get PDL Info with PDL in path", Test_05_65_DPA},
    {"66 - Get PDL Info with catalog,PDL as type and BOOKED as state", Test_05_66_DPA},
    {"67 - Get PDL Info with catalog,BOOKED as state", Test_05_67_DPA},
    {"68 - Get PDL Info with catalog,DOWNLOADING as state and sort by title", Test_05_68_DPA},
    {"69 - Get PDL Info with WRONG_PDL in path", Test_05_69_DPA},
    {"70 - Get PDL Info with WRONG_PDL in query", Test_05_70_DPA},
#ifdef ENABLE_SYNC_AND_GO
    {"71 - Get Catalog Query with transcodeItem=true", Test_05_71_DPA},
    {"72 - Get Catalog Query with transcodeItem=true filter transcodeState=BOOKED", Test_05_72_DPA},
    {"73 - Get Catalog Query with wrong transcodeItems (transcodeItem)", Test_05_73_DPA},
    {"74 - Get Catalog Query with wrong transcodeState (transcodingState) param", Test_05_74_DPA},
    {"75 - Get Catalog Query with wrong transcodeProfile (transcodingProfile) param", Test_05_75_DPA},
    {"76 - Get Catalog Query with wrong value for transcodeItems (1) param", Test_05_76_DPA},
    {"77 - GET catalog with transcodeProfile", Test_05_77_DPA},
    {"78 - GET catalog with value for transcodeProfile and transcodeState", Test_05_78_DPA},
    {"79 - GET bookings transcodeProfile and transcodeState", Test_05_79_DPA},
    {"80 - GET pdl with transcodeItems true", Test_05_80_DPA},
    {"81 - GET recordings with transcodeItems true and transcodeState", Test_05_81_DPA},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_pps_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[PPS API]", init_dpa_test_suite, clean_dpa_test_suite, pps_api_test_suite};
    return &this_suit_info;
}

CU_TestInfo get_rcmnd_list_suite[] = {
    {"01 - Recommend List - Query with Valid Panel Id", Test_06_01_DPA},
    {"02 - Recommend List - Query with Invalid Params", Test_06_02_DPA},
    {"03 - Recommend List - Query without region id", Test_06_03_DPA},
    {"04 - Recommend List - Query with count=40", Test_06_04_DPA},
    {"05 - Recommend List - Query with default count", Test_06_05_DPA},
    {"06 - Recommend List - Callback fun is NULL", Test_06_06_DPA},
    {"07 - Recommend List - User Data is NULL", Test_06_07_DPA},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_rcmnd_list_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[RECOMMENDED LIST]", init_dpa_test_suite, clean_dpa_test_suite, get_rcmnd_list_suite};
    return &this_suit_info;
}

CU_TestInfo get_upm_household_suite[] = {
    {"01 - get household locked channel list", Test_07_01_DPA},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_upm_household_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[UPM HOUSEHOLD]", init_dpa_test_suite, clean_dpa_test_suite, get_upm_household_suite};
    return &this_suit_info;
}

CU_TestInfo get_upm_userprofile_suite[] = {
    {"01 - get user profile favourite list", Test_08_01_DPA},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_upm_userprofile_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[UPM USERPROFILE]", init_dpa_test_suite, clean_dpa_test_suite, get_upm_userprofile_suite};
    return &this_suit_info;
}

CU_TestInfo get_ref_lib_planner_suite[] = {
#ifdef ENABLE_REF_API_SUPPORT

    {"01 - GET Ref Library planner data and validate", Test_01_01_REF_LIB_DPA},
    {"02 - GET Ref Library planner - invalid HTTP Method", Test_01_02_REF_LIB_DPA},
    {"03 - GET Ref Library planner - Invalid URL", Test_01_03_REF_LIB_DPA},
    {"04 - GET Ref Library planner - Use filter bookingType = event", Test_01_04_REF_LIB_DPA},
    {"05 - GET Ref Library planner - Use filter bookingType = manual", Test_01_05_REF_LIB_DPA},
    {"06 - GET Ref Library planner - Use filter bookingType with multiple (valid) values", Test_01_06_REF_LIB_DPA},
    {"07 - GET Ref Library planner - Use filter bookingType with multiple (invalid) values", Test_01_07_REF_LIB_DPA},
    {"08 - GET Ref Library planner - Use filter bookingType with multiple (invalid) values", Test_01_08_REF_LIB_DPA},
    {"09 - GET Ref Library planner - Sort the result by title in ascending order", Test_01_09_REF_LIB_DPA},
    {"10 - GET Ref Library planner - Sort the result by title in descending order", Test_01_10_REF_LIB_DPA},
    {"11 - GET Ref Library planner - Sort the result by date in ascending order", Test_01_11_REF_LIB_DPA},
    {"12 - GET Ref Library planner - Sort the result by date in descending order", Test_01_12_REF_LIB_DPA},
    {"13 - GET Ref Library planner - Sort the result by type in ascending order", Test_01_13_REF_LIB_DPA},
    {"14 - GET Ref Library planner - Sort the result by type in descending order", Test_01_14_REF_LIB_DPA},
    {"15 - GET Ref Library planner - Filter the result by recordingState (multiple) valid values", Test_01_15_REF_LIB_DPA},
    {"16 - GET Ref Library planner - Filter the result by recordingState (multiple) valid values", Test_01_16_REF_LIB_DPA},
    {"17 - GET Ref Library planner - Filter the result by recordingState (multiple) invalid values", Test_01_17_REF_LIB_DPA},
    {"18 - GET Ref Library planner - Filter the result by recordingState (multiple) invalid values", Test_01_18_REF_LIB_DPA},
    {"19 - GET Ref Library planner - Filter the result by recordingState (single) with incorrect filter name", Test_01_19_REF_LIB_DPA},
    {"20 - GET Ref Library planner - Filter the result by recordingContentState (single) with incorrect value", Test_01_20_REF_LIB_DPA},
    {"21 - GET Ref Library planner - Filter the result by recordingContentState (multiple) with valid values", Test_01_21_REF_LIB_DPA},
    {"22 - GET Ref Library planner - Filter the result by recordingContentState (multiple) with incorrect filter name", Test_01_22_REF_LIB_DPA},
    {"23 - GET Ref Library planner - Use the filter 'embed' with valid value", Test_01_23_REF_LIB_DPA},
    {"24 - GET Ref Library planner - Use the filter 'embed' with invalid value", Test_01_24_REF_LIB_DPA},
    {"25 - GET Ref Library planner - Use the embed filter with incorrect name", Test_01_25_REF_LIB_DPA},
    {"26 - GET Ref Library planner - Use multiple filters with valid values", Test_01_26_REF_LIB_DPA},
    {"27 - GET Ref Library planner - Use multiple filters with valid values", Test_01_27_REF_LIB_DPA},
    {"28 - GET Ref Library planner - Use multiple filters with valid values", Test_01_28_REF_LIB_DPA},
    {"29 - GET Ref Library planner - Use multiple filters with valid values", Test_01_29_REF_LIB_DPA},
    {"30 - GET Ref Library planner - Use multiple filters with invalid values", Test_01_30_REF_LIB_DPA},
    {"31 - GET Ref Library planner - Use multiple filters with invalid values", Test_01_31_REF_LIB_DPA},
    /* Pagination related tests */
    {"32 - GET Ref Library planner - Pagination request with default params", Test_01_32_REF_LIB_DPA},
    {"33 - GET Ref Library planner - Pagination request with valid offset", Test_01_33_REF_LIB_DPA},
    {"34 - GET Ref Library planner - Pagination request with valid offset (negative)", Test_01_34_REF_LIB_DPA},
    {"35 - GET Ref Library planner - Pagination request with invalid offset", Test_01_35_REF_LIB_DPA},
    {"36 - GET Ref Library planner - Pagination request with valid limit", Test_01_36_REF_LIB_DPA},
    {"37 - GET Ref Library planner - Pagination request with invalid limit", Test_01_37_REF_LIB_DPA},
    {"38 - GET Ref Library planner - Pagination request with invalid limit (negative)", Test_01_38_REF_LIB_DPA},
    {"39 - GET Ref Library planner - Pagination request with valid locator", Test_01_39_REF_LIB_DPA},
    {"40 - GET Ref Library planner - Pagination request with invalid locator", Test_01_40_REF_LIB_DPA},
    {"41 - GET Ref Library planner - Pagination request with valid combination", Test_01_41_REF_LIB_DPA},
    {"42 - GET Ref Library planner - Pagination request with invalid combination", Test_01_42_REF_LIB_DPA},
    {"43 - GET Ref Library planner - Pagination request with invalid combination (negative limit)", Test_01_43_REF_LIB_DPA},
    /*Transcode Booking data related tests*/
#ifdef ENABLE_SYNC_AND_GO
    {"44 - GET Ref Library planner - Use the filter 'embed' with valid value for transcode bookings", Test_01_44_REF_LIB_DPA},
    {"45 - GET Ref Library planner - Use the embed filter with incorrect name", Test_01_45_REF_LIB_DPA},
    {"46 - GET Ref Library planner - Use multiple filters along with transcodeBooking values", Test_01_46_REF_LIB_DPA},
    {"47 - GET Ref Library planner - Use both event and transcode booking embed values", Test_01_47_REF_LIB_DPA},
#endif
    {"48 - GET Ref Library planner - VOD filters[type,download state,content state]", Test_01_48_REF_LIB_DPA},
    {"49 - GET Ref Library planner - Use the filter 'embed' with valid reminder value", Test_01_49_REF_LIB_DPA},
    {"50 - GET Ref Library planner - Use the filter 'embed' with invalid reminder value", Test_01_50_REF_LIB_DPA},
    {"51 - GET Ref Library planner - Use the filter 'embed' with valid reminder value but invalid method", Test_01_51_REF_LIB_DPA},
    /* Season based GET query */
    {"52 - GET Ref Library planner - Use the filter 'season' with valid value", Test_01_52_REF_LIB_DPA},
    {"53 - GET Ref Library planner - Use the filter 'season' with multiple valid value", Test_01_53_REF_LIB_DPA},
    {"54 - GET Ref Library planner - Use the filter 'season' with invalid value", Test_01_54_REF_LIB_DPA},
    {"55 - GET Ref Library planner - Use the filter 'season' with invalid value", Test_01_55_REF_LIB_DPA},
    {"56 - GET Ref Library planner - Use the filter 'season' with valid values and embed option", Test_01_56_REF_LIB_DPA},
    {"57 - GET Ref Library planner - Use the filter 'season' with to get season data from signup ", Test_01_57_REF_LIB_DPA},
    /*Transcode state filter related tests*/
#ifdef ENABLE_SYNC_AND_GO
    {"58 - GET Ref Library planner - Use the filter 'transcodeState' with valid value for transcodeState ", Test_01_58_REF_LIB_DPA},
    {"59 - GET Ref Library planner - Use the filter 'transcodeState' with multiple valid value for transcodeState ", Test_01_59_REF_LIB_DPA},
    {"60 - GET Ref Library planner - Use the filter 'transcodeState' with invalid value for transcodeState ", Test_01_60_REF_LIB_DPA},
    {"61 - GET Ref Library planner - Use the filter 'transcodeState' with valid value for transcodeState and valid booking type as event ",
    Test_01_61_REF_LIB_DPA},
    {"62 - GET Ref Library planner - Use the filter 'transcodeState' with valid value for transcodeState and valid booking type as vod ",
    Test_01_62_REF_LIB_DPA},
    {"63 - GET Ref Library planner - Use the filter 'transcodeState' with valid value for transcodeState and invalid booking type ",
    Test_01_63_REF_LIB_DPA},
    {"64 - GET Ref Library planner - Use the filter 'transcodeState' with valid value for transcodeState and valid booking type.as event and vod ",
    Test_01_64_REF_LIB_DPA},
    {"65 - GET Ref Library planner - Use the filter 'transcodeState' with invalid name ", Test_01_65_REF_LIB_DPA},
    {"66 - GET Ref Library planner - Use the filter 'transcodeState' with valid value for transcodeState and embed filter as transcodeBooking ",
    Test_01_66_REF_LIB_DPA},
    {"67 - GET Ref Library planner - Use the filter 'transcodeState' with valid value and embed filter as transcodeBooking and booking type as event and vod ",
    Test_01_67_REF_LIB_DPA},
#endif

    /* Planner filter : Collapse [TRUE/FALSE] */
    {"68 - GET Ref Library planner - Invalid test scenrio w.r.t Collapse ", Test_01_68_REF_LIB_DPA},
    {"69 - GET Ref Library planner - Success Test Cases with Collapse 'TRUE' ", Test_01_69_REF_LIB_DPA},
    {"70 - GET Ref Library planner - Success Test Cases with Collapse 'FALSE' ", Test_01_70_REF_LIB_DPA},

    /* Planner filter : reminderState */
    {"71 - GET Ref Library planner - Invalid test scenario with incorrect reminderState", Test_01_71_REF_LIB_DPA},
    {"72 - GET Ref Library planner - Valid test scenario with correct reminderState", Test_01_72_REF_LIB_DPA},
#ifdef ENABLE_SYNC_AND_GO
    {"73 - GET Ref Library planner - Test the combination of filters", Test_01_73_REF_LIB_DPA},
#endif
    {"74 - GET Ref Library planner - q search", Test_01_74_REF_LIB_DPA},
#if defined (ENABLE_SYNC_AND_GO) && defined (FEATURE_SERIES_TRANSCODE_SUPPORT)
    {"75 - GET Ref Library planner - Test embed=transcodeBooking,seasonTranscodeBooking", Test_01_75_REF_LIB_DPA},
    {"76 - GET Ref Library planner - Test embed=seasonTranscodeBooking", Test_01_76_REF_LIB_DPA},
    {"77 - GET Ref Library planner - Test embed=seasonTranscodeBookingss", Test_01_77_REF_LIB_DPA},
    {"78 - GET Ref Library planner - Test collapse=true and embed=transcodeSeasonBooking", Test_01_78_REF_LIB_DPA},
    {"79 - GET Ref Library planner - Test collapse=true and embed=transcodeSeasonBookingsss", Test_01_79_REF_LIB_DPA},
    {"80 - GET Ref Library planner - Test embed=transcodeSeasonBooking with bookingType=season", Test_01_80_REF_LIB_DPA},
    {"81 - GET Ref Library planner - bookingType=season and embed=transcodeSeasonBookingsss", Test_01_81_REF_LIB_DPA},
#endif
    {"82 - GET Ref Library planner - Test collapse=true and seriesFilter=onlySeries - valid test", Test_01_82_REF_LIB_DPA},
    {"83 - GET Ref Library planner - Test collapse=true and seriesFilter=onlySeriessss - invalid test", Test_01_83_REF_LIB_DPA},
    {"84 - GET Ref Library planner - Test sort=-date,+title  valid test", Test_01_84_REF_LIB_DPA},
    {"85 - GET Ref Library planner - Test sort=-date,-title  valid test", Test_01_85_REF_LIB_DPA},
    {"86 - GET Ref Library planner - Test bookingType=remote  - valid test", Test_01_86_REF_LIB_DPA},
    {"87 - GET Ref Library planner - Test bookingType=remoteeeee  - invalid test", Test_01_87_REF_LIB_DPA},
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
    {"88 - GET Ref Library planner - Test bookingType=remoteOperator  - valid test", Test_01_88_REF_LIB_DPA},
    {"89 - GET Ref Library planner - Test bookingType=remoteOpesssratorss  - invalid test", Test_01_89_REF_LIB_DPA},
#endif /* ENABLE_REMOTE_OPERATOR_BOOKING */
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ref_lib_planner_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF AGG_LIB_PLANNER]", init_dpa_test_suite, clean_dpa_test_suite, get_ref_lib_planner_suite};
    return &this_suit_info;
}

CU_TestInfo get_ref_user_profile_suite[] = {
#ifdef ENABLE_REF_API_SUPPORT
    {"01 - GET Ref user profile data and validate", Test_01_01_REF_USER_PROF_DPA},
    {"02 - GET Ref user profile - invalid HTTP Method", Test_01_02_REF_USER_PROF_DPA},
    {"03 - GET Ref user profile - Invalid URL", Test_01_03_REF_USER_PROF_DPA},
    {"04 - GET Ref user profile - Invalid URL", Test_01_04_REF_USER_PROF_DPA},
    {"05 - GET Ref user profile - Invalid user profile ID", Test_01_05_REF_USER_PROF_DPA},
    {"06 - GET Ref user profile blocked data and validate", Test_01_06_REF_USER_PROF_BLK_DPA},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ref_user_profile_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF USER_PROFILE]", init_dpa_test_suite, clean_dpa_test_suite, get_ref_user_profile_suite};
    return &this_suit_info;
}


CU_TestInfo chan_lst_test_suite[] = {
#ifdef  ENABLE_REF_API_SUPPORT
    {"01 - Channel List - Correct Path /Channels ", Test_01_01_REF_CHANNELS_DPA},
    {"02 - Channel List - Correct path, but Path length is 0 ", Test_01_02_REF_CHANNELS_DPA},
    {"03 - Channel List - Path is NULL ", Test_01_03_REF_CHANNELS_DPA},
    {"04 - Channel List - invalid method PUT ", Test_01_04_REF_CHANNELS_DPA},
    {"05 - Channel List - CallBack  NULL ", Test_01_05_REF_CHANNELS_DPA},
    {"06 - Channel List - Req Param  NULL ", Test_01_06_REF_CHANNELS_DPA},
    {"07 - Channel List - Valid request wrt pagination ", Test_01_07_REF_CHANNELS_DPA},
    {"08 - Channel List - Invalid request wrt pagination ", Test_01_08_REF_CHANNELS_DPA},
    {"09 - Channel List - Valid channel list with no params /channels/{channelId}  ",Test_01_09_REF_VALID_CHANNELS_NO_QUERY_DPA},
    {"10 - Channel List - Valid channel list with params/channels/{channelId}  ",Test_01_10_REF_VALID_CHANNELS_VALID_QUERY_DPA},
    {"11 - Channel List - inValid channel list /channels/{channelId}  ",Test_01_11_REF_INVALID_CHANNELS_DPA},
    CU_TEST_INFO_NULL
#endif
};

CU_SuiteInfo * get_ref_channels_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF CHANNELS ]", init_dpa_test_suite, clean_dpa_test_suite, chan_lst_test_suite};
    return &this_suit_info;
}

CU_TestInfo get_ref_content_instances_suite[] = {
#ifdef ENABLE_REF_API_SUPPORT
    {"01 - GET Ref content instances - valid params (dvb://172.1.1;9864)", Test_01_REF_CI_DPA},
    {"02 - GET Ref content instances - invalid path (_dvb://172.1.1;9864)", Test_02_REF_CI_DPA},
    {"03 - GET Ref content instances - invalid path (dvb://172.1.1;9864_)", Test_03_REF_CI_DPA},
    {"04 - GET Ref content instances - invalid path (dvb://xyz)", Test_04_REF_CI_DPA},
    {"05 - GET Ref content instances - invalid method (POST)", Test_05_REF_CI_DPA},
    {"06 - GET Ref content instances - invalid method (PUT)", Test_06_REF_CI_DPA},
    {"07 - GET Ref content instances - invalid path (xyz)", Test_07_REF_CI_DPA},
    {"08 - GET Ref content instances - valid path (PEL:PVR://1)", Test_08_REF_CI_DPA},
    {"09 - GET Ref content instances - invalid path (_PEL:PVR://1)", Test_09_REF_CI_DPA},
    {"10 - GET Ref content instances - invalid path (PEL:PVR://1_)", Test_10_REF_CI_DPA},
    {"11 - GET Ref content instances - invalid path (PEL:xyz)", Test_11_REF_CI_DPA},
    {"12 - GET Ref content instances - NULL validation (NULL)", Test_12_REF_CI_DPA},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ref_content_instances_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF CONTENTINSTANCES]", init_dpa_test_suite, clean_dpa_test_suite, get_ref_content_instances_suite};
    return &this_suit_info;
}

CU_TestInfo usb_content_listing_instances_suite[] = {
#ifdef ENABLE_REF_API_SUPPORT
    {"01 - GET USB content list - invalid params (NULL request_params_path)", Test_01_USB_CONTENT_LISTING_DPA},
    {"02 - GET USB content list - invalid params (NULL All NULL paramaters )", Test_02_USB_CONTENT_LISTING_DPA},
    {"03 - GET USB content list - invalid params (NULL json_context)", Test_03_USB_CONTENT_LISTING_DPA},
    {"04 - GET USB content list - invalid params (NULL invalid POST)", Test_04_USB_CONTENT_LISTING_DPA},
    {"05 - GET USB content list - invalid params (NULL invalid limit query)", Test_05_USB_CONTENT_LISTING_DPA},
    {"06 - GET USB content list - invalid params (NULL invalid offset query)", Test_06_USB_CONTENT_LISTING_DPA},
    {"07 - GET USB content list - invalid params (NULL invalid offset and limit query)", Test_07_USB_CONTENT_LISTING_DPA},
    {"08 - GET USB content list - valid params (dir query)", Test_08_USB_CONTENT_LISTING_DPA},
    {"09 - GET USB content list - valid params (file query)", Test_09_USB_CONTENT_LISTING_DPA},
    {"10 - GET USB content list - invalid params (invalid query name)", Test_10_USB_CONTENT_LISTING_DPA},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_usb_content_listing_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[USB CONTENT LISTING]", init_dpa_test_suite, clean_dpa_test_suite, usb_content_listing_instances_suite};
    return &this_suit_info;
}

CU_TestInfo grid_lst_test_suite[] = {
#ifdef ENABLE_IBSI_SUPPORT
    {"01 - Grid List - Correct Path /agg/grid ", Test_01_REF_GRID_DPA},
    {"02 - Grid List - Correct path with valid query params ", Test_02_REF_GRID_DPA},
    {"03 - Grid List - negative duration ", Test_03_REF_GRID_DPA},
    {"04 - Grid List - negative limit ", Test_04_REF_GRID_DPA},
    {"05 - Grid List - valid pagination url ", Test_05_REF_GRID_DPA},
    {"06 - Grid List - valid pagination url with negative offset ", Test_06_REF_GRID_DPA},
    {"07 - Grid List - negative offset ", Test_07_REF_GRID_DPA},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ref_grid_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF GRID ]", init_dpa_test_suite, clean_dpa_test_suite, grid_lst_test_suite};
    return &this_suit_info;
}

CU_TestInfo content_lst_test_suite[] = {
#ifdef ENABLE_IBSI_SUPPORT
    {"01 - content search List - Correct Path /agg/content ", Test_01_REF_CONTENT_DPA},
    {"02 - content search List - Correct path with valid query params ", Test_02_REF_CONTENT_DPA},
    {"03 - content search List - negative duration ", Test_03_REF_CONTENT_DPA},
    {"04 - content search List - negative limit ", Test_04_REF_CONTENT_DPA},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ref_content_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REF CONTENT ]", init_dpa_test_suite, clean_dpa_test_suite, content_lst_test_suite};
    return &this_suit_info;
}

CU_TestInfo ral_test_suite[] = {
#ifdef IP_REF_SI_CLIENT
    {"01 - Test_01_REF_API_ProcessServiceListRequest", Test_01_REF_API_ProcessServiceListRequest},
    {"02 - Test_02_REF_API_ProcessServiceListResponse_valid_payload", Test_02_REF_API_ProcessServiceListResponse_valid_payload},
    {"03 - Test_03_REF_API_ProcessServiceListResponse_invalid_payload", Test_03_REF_API_ProcessServiceListResponse_invalid_payload},
    {"04 - Test_04_REF_API_ProcessServiceListResponse_http_code_204", Test_04_REF_API_ProcessServiceListResponse_http_code_204},
    {"05 - Test_05_REF_API_ProcessServiceListResponse_http_code_400", Test_05_REF_API_ProcessServiceListResponse_http_code_400},
    {"06 - Test_06_REF_API_ProcessServiceListResponse_http_code_404", Test_06_REF_API_ProcessServiceListResponse_http_code_404},
#endif
	CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ral_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[IP service list]", init_dpa_test_suite, clean_dpa_test_suite, ral_test_suite};
    return &this_suit_info;
}

CU_TestInfo mw_booking_info_test_suite[] = {
#ifdef ENABLE_INFINITE_UX_SUPPORT
{"01 - Invalid Path Validation ", Test_01_MWBookingInfo},
{"02 - Invalid Path Validation ", Test_02_MWBookingInfo},
{"03 - Invalid Path Validation ", Test_03_MWBookingInfo},
{"04 - Invalid Path Validation ", Test_04_MWBookingInfo},
{"05 - Invalid Path Validation ", Test_05_MWBookingInfo},
{"06 - Invalid Path Validation ", Test_06_MWBookingInfo},
{"07 - Invalid Path Validation ", Test_07_MWBookingInfo},
{"08 - Invalid Path Validation ", Test_08_MWBookingInfo},
{"09 - Invalid Path Validation ", Test_09_MWBookingInfo},
{"10 - Invalid Path Validation ", Test_10_MWBookingInfo},
{"11 - Invalid Path Validation ", Test_11_MWBookingInfo},
{"12 - Invalid Path Validation ", Test_12_MWBookingInfo},
{"13 - Invalid Path Validation ", Test_13_MWBookingInfo},
{"14 - Invalid Path Validation ", Test_14_MWBookingInfo},
{"15 - Invalid Path Validation ", Test_15_MWBookingInfo},
{"16 - Invalid Path Validation ", Test_16_MWBookingInfo},
{"17 - Valid Path "             , Test_17_MWBookingInfo},
#endif
CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_mw_booking_info_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[REST MW Booking Info]", init_dpa_test_suite, clean_dpa_test_suite, mw_booking_info_test_suite};
    return &this_suit_info;
}


