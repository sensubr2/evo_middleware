#include <stdio.h>
#include "xdebug_ng.h"

/* To compile:
 gcc -Wall -I../export/ -DXDEBUG_CONFIG_DIRECT_PRINTF=printf pctest.c -o pctest_nondebug
 gcc -Wall -I../export/ -DXDEBUG_CONFIG_DIRECT_PRINTF=printf -DXDEBUG_LAB_COMPILE_LEVEL pctest.c -o pctest_debug
 gcc -Wall -I../export/ -DXDEBUG_CONFIG_DIRECT_PRINTF=printf -DXDEBUG_FLD_COMPILE_LEVEL pctest.c -o pctest_debug_fld
 gcc -Wall -I../export/ -DXDEBUG_CONFIG_DIRECT_PRINTF=printf -DXDEBUG_LAB_COMPILE_LEVEL -DXDEBUG_LEVEL_API_ENABLE -DXDEBUG_LEVEL_MSG_ENABLE -DXDEBUG_LEVEL_EVN_ENABLE pctest.c -o pctest_debug_all
 gcc -Wall -I../export/ -DXDEBUG_CONFIG_DIRECT_PRINTF=printf -DXDEBUG_LAB_COMPILE_LEVEL pctest.c -o pctest_debug -DXDEBUG_CONFIG_DIRECT_PRINTF_ASSERT=check_halt
*/

XDEBUG_DEFINE_VAR(TST)
XDEBUG_DEFINE_FILE(__FILE__,TST)

static int check_halt(const char * file, const char * function, int line, int expr, char * expr_str);
static void test_fatal(void);
static void test_error(void);
static void test_warning(void);
static void test_caution(void);
static void test_milestone(void);
static void test_low_report(void);
static void test_high_report(void);
static void test_api(void);
static void test_eapi(void);
static void test_event(void);
static void test_msg(void);
static void test_dev(void);
static void test_xerr(void);
static void test_assert(void);
int main(void) {
    XDEBUG_DEFINE_FUNC(main)
	;

    test_assert();
    test_fatal();
    test_error();
    test_warning();
    test_caution();
    test_milestone();
    test_low_report();
    test_high_report();
    test_api();
    test_eapi();
    test_event();
    test_msg();
    test_dev();
    test_xerr();
    return 0;
}

static void test_fatal(void) {
    XDEBUG_DEFINE_FUNC(test_fatal)
	;
    XDEBUG_FATAL_0(0u, "Test0");
    XDEBUG_FATAL_1(0u, "Test1 %d", 1);
    XDEBUG_FATAL_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_FATAL_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_FATAL_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_FATAL_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_FATAL_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_FATAL_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_FATAL_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_FATAL_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_FATAL_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_error(void) {
    XDEBUG_DEFINE_FUNC(test_error)
	;
    XDEBUG_ERROR_0(0u, "Test0");
    XDEBUG_ERROR_1(0u, "Test1 %d", 1);
    XDEBUG_ERROR_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_ERROR_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_ERROR_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_ERROR_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_ERROR_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_ERROR_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_ERROR_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_ERROR_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_ERROR_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_warning(void) {
    XDEBUG_DEFINE_FUNC(test_warning)
	;
    XDEBUG_WARNING_0(0u, "Test0");
    XDEBUG_WARNING_1(0u, "Test1 %d", 1);
    XDEBUG_WARNING_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_WARNING_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_WARNING_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_WARNING_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_WARNING_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_WARNING_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_WARNING_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_WARNING_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_WARNING_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_caution(void) {
    XDEBUG_DEFINE_FUNC(test_caution)
	;
    XDEBUG_CAUTION_0(0u, "Test0");
    XDEBUG_CAUTION_1(0u, "Test1 %d", 1);
    XDEBUG_CAUTION_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_CAUTION_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_CAUTION_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_CAUTION_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_CAUTION_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_CAUTION_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_CAUTION_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_CAUTION_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_CAUTION_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_milestone(void) {
    XDEBUG_DEFINE_FUNC(test_milestone)
	;
    XDEBUG_MILESTONE_0(0u, "Test0");
    XDEBUG_MILESTONE_1(0u, "Test1 %d", 1);
    XDEBUG_MILESTONE_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_MILESTONE_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_MILESTONE_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_MILESTONE_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_MILESTONE_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_MILESTONE_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_MILESTONE_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_MILESTONE_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_MILESTONE_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_low_report(void) {
    XDEBUG_DEFINE_FUNC(test_low_report)
	;
    XDEBUG_LOW_REPORT_0(0u, "Test0");
    XDEBUG_LOW_REPORT_1(0u, "Test1 %d", 1);
    XDEBUG_LOW_REPORT_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_LOW_REPORT_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_LOW_REPORT_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_LOW_REPORT_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_LOW_REPORT_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_LOW_REPORT_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_LOW_REPORT_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_LOW_REPORT_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_LOW_REPORT_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_high_report(void) {
    XDEBUG_DEFINE_FUNC(test_high_report)
	;
    XDEBUG_HIGH_REPORT_0(0u, "Test0");
    XDEBUG_HIGH_REPORT_1(0u, "Test1 %d", 1);
    XDEBUG_HIGH_REPORT_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_HIGH_REPORT_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_HIGH_REPORT_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_HIGH_REPORT_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_HIGH_REPORT_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_HIGH_REPORT_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_HIGH_REPORT_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_HIGH_REPORT_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_HIGH_REPORT_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_api(void) {
    XDEBUG_DEFINE_FUNC(test_api)
	;
    XDEBUG_API_0(0u, "Test0");
    XDEBUG_API_1(0u, "Test1 %d", 1);
    XDEBUG_API_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_API_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_API_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_API_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_API_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_API_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_API_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_API_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_API_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
    XDEBUG_APIENTER_0(0u, "Test0");
    XDEBUG_APIENTER_1(0u, "Test1 %d", 1);
    XDEBUG_APIENTER_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_APIENTER_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_APIENTER_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_APIENTER_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_APIENTER_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_APIENTER_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_APIENTER_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_APIENTER_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_APIENTER_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
    XDEBUG_APIEXIT_0(0u, "Test0");
    XDEBUG_APIEXIT_1(0u, "Test1 %d", 1);
    XDEBUG_APIEXIT_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_APIEXIT_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_APIEXIT_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_APIEXIT_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_APIEXIT_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_APIEXIT_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_APIEXIT_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_APIEXIT_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_APIEXIT_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_eapi(void) {
    XDEBUG_DEFINE_FUNC(test_eapi)
	;
    XDEBUG_EAPI_0(0u, "Test0");
    XDEBUG_EAPI_1(0u, "Test1 %d", 1);
    XDEBUG_EAPI_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_EAPI_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_EAPI_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_EAPI_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_EAPI_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_EAPI_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_EAPI_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_EAPI_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_EAPI_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
    XDEBUG_EAPIENTER_0(0u, "Test0");
    XDEBUG_EAPIENTER_1(0u, "Test1 %d", 1);
    XDEBUG_EAPIENTER_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_EAPIENTER_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_EAPIENTER_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_EAPIENTER_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_EAPIENTER_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_EAPIENTER_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_EAPIENTER_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_EAPIENTER_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_EAPIENTER_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
    XDEBUG_EAPIEXIT_0(0u, "Test0");
    XDEBUG_EAPIEXIT_1(0u, "Test1 %d", 1);
    XDEBUG_EAPIEXIT_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_EAPIEXIT_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_EAPIEXIT_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_EAPIEXIT_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_EAPIEXIT_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_EAPIEXIT_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_EAPIEXIT_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_EAPIEXIT_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_EAPIEXIT_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
    XDEBUG_EXTBEFORE_0(0u, "Test0");
    XDEBUG_EXTBEFORE_1(0u, "Test1 %d", 1);
    XDEBUG_EXTBEFORE_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_EXTBEFORE_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_EXTBEFORE_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_EXTBEFORE_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_EXTBEFORE_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_EXTBEFORE_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_EXTBEFORE_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_EXTBEFORE_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_EXTBEFORE_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
    XDEBUG_EXTAFTER_0(0u, "Test0");
    XDEBUG_EXTAFTER_1(0u, "Test1 %d", 1);
    XDEBUG_EXTAFTER_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_EXTAFTER_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_EXTAFTER_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_EXTAFTER_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_EXTAFTER_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_EXTAFTER_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_EXTAFTER_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_EXTAFTER_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_EXTAFTER_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_event(void) {
    XDEBUG_DEFINE_FUNC(test_event)
	;
    XDEBUG_EVN_0(0u, "Test0");
    XDEBUG_EVN_1(0u, "Test1 %d", 1);
    XDEBUG_EVN_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_EVN_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_EVN_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_EVN_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_EVN_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_EVN_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_EVN_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_EVN_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_EVN_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_dev(void) {
    XDEBUG_DEFINE_FUNC(test_event)
	;
    XDEBUG_DEV_0(0u, "Test0");
    XDEBUG_DEV_1(0u, "Test1 %d", 1);
    XDEBUG_DEV_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_DEV_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_DEV_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_DEV_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_DEV_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_DEV_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_DEV_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_DEV_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_DEV_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}
static void test_msg(void) {
    XDEBUG_DEFINE_FUNC(test_msg)
	;
    XDEBUG_MSG_0(0u, "Test0");
    XDEBUG_MSG_1(0u, "Test1 %d", 1);
    XDEBUG_MSG_2(0u, "Test2 %d %d", 1, 2);
    XDEBUG_MSG_3(0u, "Test3 %d %d %d", 1,2,3);
    XDEBUG_MSG_4(0u, "Test4 %d %d %d %d", 1,2,3,4);
    XDEBUG_MSG_5(0u, "Test5 %d %d %d %d %d", 1,2,3,4,5);
    XDEBUG_MSG_6(0u, "Test6 %d %d %d %d %d %d", 1,2,3,4,5,6);
    XDEBUG_MSG_7(0u, "Test7 %d %d %d %d %d %d %d", 1,2,3,4,5,6,7);
    XDEBUG_MSG_8(0u, "Test8 %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8);
    XDEBUG_MSG_9(0u, "Test9 %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9);
    XDEBUG_MSG_10(0u, "Test10 %d %d %d %d %d %d %d %d %d %d", 1,2,3,4,5,6,7,8,9,10);
}

void test_xjmp_go() {
    XDEBUG_DEFINE_FUNC(test_xjmp_go)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XJMP_GO(1 == 1);
    XDEBUG_MILESTONE_0(0u,"True");
    XJMP_GO(1 == 0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}
void test_xjmp_go_p() {
    XDEBUG_DEFINE_FUNC(test_xjmp_go_p)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XJMP_GO_P(1,1);
    XDEBUG_MILESTONE_0(0u,"True");
    XJMP_GO_P(1,0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}

void test_xjmp_go_s() {
    XDEBUG_DEFINE_FUNC(test_xjmp_go_s)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XJMP_GO_S(1 == 1);
    XDEBUG_MILESTONE_0(0u,"True");
    XJMP_GO_S(1 == 0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}
void test_xerr_go() {
    XDEBUG_DEFINE_FUNC(test_xerr_go)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XERR_GO(1 == 1);
    XDEBUG_MILESTONE_0(0u,"True");
    XERR_GO(1 == 0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}
void test_xerr_go_p() {
    XDEBUG_DEFINE_FUNC(test_xerr_go_p)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XERR_GO_P(1,1);
    XDEBUG_MILESTONE_0(0u,"True");
    XERR_GO_P(1,0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}

void test_xerr_go_s() {
    XDEBUG_DEFINE_FUNC(test_xerr_go_s)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XERR_GO_S(1 == 1);
    XDEBUG_MILESTONE_0(0u,"True");
    XERR_GO_S(1 == 0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}

void test_xerr_ab(void) {
    XDEBUG_DEFINE_FUNC(test_xerr_ab)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XERR_AB(1==1);
    XDEBUG_MILESTONE_0(0u,"True");
    XERR_AB(1==0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}

void test_xerr_ab_p(void) {
    XDEBUG_DEFINE_FUNC(test_xerr_ab_p)
	;
    XDEBUG_MILESTONE_0(0u,"Entry");
    XERR_AB_P(1,1);
    XDEBUG_MILESTONE_0(0u,"True");
    XERR_AB_P(1,0);
    XDEBUG_MILESTONE_0(0u,"False");
XDEBUG_EXIT_POINT_N:
    XDEBUG_MILESTONE_0(0u,"Done");
}

static void test_xerr(void) {
    test_xerr_go();
    test_xerr_go_p();
    test_xerr_go_s();
    test_xerr_ab();
    test_xerr_ab_p();
    test_xjmp_go();
    test_xjmp_go_p();
    test_xjmp_go_s();
}
static void test_assert(void) {
    XDEBUG_DEFINE_FUNC(test_assert)
	;
    XDEBUG_ASSERT(1 == 1);
    XDEBUG_ASSERT(1 == 0);
    XDEBUG_ASSERT_ZERO("Always False");
}


static int check_halt(const char * file, const char * function, int line, int expr, char * expr_str)
{
    static int i=0;
    printf("Checking assert from %s:%d (%s): %s evaluated as %d\n",file,line,function,expr_str,expr);
    i++;
    if (i < 5) {
	return 1;
    } else {
	return 0;
    }
}
