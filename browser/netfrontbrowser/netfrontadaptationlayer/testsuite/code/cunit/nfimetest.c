/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  IME Plugins
*  File Name           :  nfimetest.c
*  Author              :  Suraj Naik
*
*  Description         :  NetFront IME Plugins Chinese features.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#if defined(CUNIT_FRAME_WORK) && defined(FEATURE_CHINESE_INPUT_METHOD)
#include "Automated.h"
#include "TestDB.h"

#include "apitype.h"
#include "appevent.h"

#include "nfengine.h"
#include "nfunittest.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_UNITTEST_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

char dummy; 
NPP                     g_ime_in_instance = (NPP)&dummy; 
static TNDCObjectInfo   f_ime_in_obj_info; 
static TNDCMethodInfo   f_ime_in_method_info; 
static slim_int         f_ime_ret; 
TNDCValue               g_ime_f_result; 
static UBYTE            *f_ime_msg; 

static slim_bool        f_result;

static void Ime_UnitTestExecute(void);
static int Ime_InitSuite(void);
static int Ime_CleanSuite(void);

static void GetPinYinTC1(void);
static void GetPinYinTC2(void);
static void GetPinYinTC3(void);
static void GetPinYinTC4(void);
static void GetPinYinTC5(void);
static void GetPinYinTC6(void);
static void GetPinYinTC7(void);
static void GetPinYinTC8(void);
static void GetPinYinTC9(void);
static void GetPinYinTC10(void);
static void GetPinYinTC11(void);
static void GetPinYinTC12(void);
static void GetPinYinTC13(void);

static void GetChineseCharTC1(void);
static void GetChineseCharTC2(void);
static void GetChineseCharTC3(void);
static void GetChineseCharTC4(void);
static void GetChineseCharTC5(void);
static void GetChineseCharTC6(void);
static void GetChineseCharTC7(void);
static void GetChineseCharTC8(void);
static void GetChineseCharTC9(void);
static void GetChineseCharTC10(void);
static void GetChineseCharTC11(void);
static void GetChineseCharTC12(void);
static void GetChineseCharTC13(void);
static void GetChineseCharTC14(void);
static void GetChineseCharTC15(void);
static void GetChineseCharTC16(void);
static void GetChineseCharTC17(void);
static void GetChineseCharTC18(void);
static void GetChineseCharTC19(void);

static void PinyinArrayTC1(void);

/* Prototype for external functions */
extern slim_int Ime_GetPinYin(_in_ NPP in_instance, _in_ TNDCObjectInfo *in_obj, _in_ TNDCMethodInfo *in_info,
    _in_ slim_int in_argc, _in_ slim_char **in_argv, _out_ TNDCValue *out_f_result);
	
extern slim_int Ime_GetChineseChar(_in_ NPP in_instance, _in_ TNDCObjectInfo *in_obj, _in_ TNDCMethodInfo *in_info,
    _in_ slim_int in_argc, _in_ slim_char **in_argv, _out_ TNDCValue *out_f_result);
	
extern UBYTE* ComputePinyinArray(_in_ UBYTE **out_pinyin, _in_ ULONG pinyin_cnt_size);

void cunit_Ime(void)
{
    NF_ENTRY_DBG(("cunit_IMEPlugins"));

    CU_initialize_registry();
    Ime_UnitTestExecute();
    CU_set_output_filename("IMEPlugins");
    CU_automated_run_tests();
    CU_list_tests_to_file();

    NF_EXIT_DBG(("cunit_IMEPlugins"));
}

static void Ime_UnitTestExecute(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle  = NULL;

    suite_handle = CU_add_suite( "IMEPlugins_UnitTest", Ime_InitSuite, Ime_CleanSuite );
	/*Get PinYin API Testcases*/
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC1", GetPinYinTC1);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC2", GetPinYinTC2);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC3", GetPinYinTC3);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC4", GetPinYinTC4);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC5", GetPinYinTC5);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC6", GetPinYinTC6);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC7", GetPinYinTC7);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC8", GetPinYinTC8);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC9", GetPinYinTC9);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC10", GetPinYinTC10);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC11", GetPinYinTC11);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC12", GetPinYinTC12);
	test_handle  = CU_add_test(suite_handle, "GetPinYinTC13", GetPinYinTC13);
	/*Get ChineseChar API Testcases*/
    test_handle  = CU_add_test(suite_handle, "GetChineseCharTC1", GetChineseCharTC1);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC2", GetChineseCharTC2);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC3", GetChineseCharTC3);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC4", GetChineseCharTC4);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC5", GetChineseCharTC5);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC6", GetChineseCharTC6);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC7", GetChineseCharTC7);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC8", GetChineseCharTC8);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC9", GetChineseCharTC9);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC10", GetChineseCharTC10);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC11", GetChineseCharTC11);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC12", GetChineseCharTC12);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC13", GetChineseCharTC13);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC14", GetChineseCharTC14);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC15", GetChineseCharTC15);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC16", GetChineseCharTC16);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC17", GetChineseCharTC17);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC18", GetChineseCharTC18);
	test_handle  = CU_add_test(suite_handle, "GetChineseCharTC19", GetChineseCharTC19);
	/*PinyinArray API Testcases */  
	test_handle  = CU_add_test(suite_handle, "ComputePinYinTC1", PinyinArrayTC1);
}

static int Ime_InitSuite(void)
{
    return(0);
}

static int Ime_CleanSuite(void)
{
    return(0);
}

/* Get_PinYin API testing*/
static void GetPinYinTC1(void)
{
    slim_char *argv1[] = {
                           (slim_char *)"100"
                         };

    f_ime_msg  = (UBYTE*) "Get_PinYin: passing argc as invalid value";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv1, &g_ime_f_result);
	f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC2(void)
{
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing argv as NULL";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, slim_nil, &g_ime_f_result);
	f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC3(void)
{
	    slim_char *argv3[] = {
                           (slim_char *)"00"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing invalid numeric as 00";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv3, &g_ime_f_result);
	f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC4(void)
{
	    slim_char *argv4[] = {
                           (slim_char *)" .."
                         };	
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing invalid value as space and ..";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv4, &g_ime_f_result);
 	f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}

static void GetPinYinTC5(void)
{
	    slim_char *argv5[] = {
                           (slim_char *)"@$"
                         };	
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing argc value special symbol";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv5, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC6(void)
{
	    slim_char *argv6[] = {
                           (slim_char *)"ABcd"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing argc value as character";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv6, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}	
static void GetPinYinTC7(void)
{
	    slim_char *argv7[] = {
                           (slim_char *)"1"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing argc value as single digit";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv7, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}	
static void GetPinYinTC8(void)
{
	    slim_char *argv8[] = {
                           (slim_char *)"7482642"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing invalid max numeric number";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv8, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_false);
}
static void GetPinYinTC9(void)
{
	    slim_char *argv9[] = {
                           (slim_char *)"24"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing valid parameter";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv9, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
    CU_ASSERT_EQUAL(f_result, slim_true);
}	
static void GetPinYinTC10(void)
{
	    slim_char *argv10[] = {
                           (slim_char *)"88"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing valid numeric as 88";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv10, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC11(void)
{
	    slim_char *argv11[] = {
                           (slim_char *)"78"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing valid parameter";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance,&f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv11, &g_ime_f_result);
	f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC12(void)
{
	    slim_char *argv12[] = {
                           (slim_char *)"54664"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing valid 5 numeric number";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv12, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetPinYinTC13(void)
{
	    slim_char *argv13[] = {
                           (slim_char *)"748264"
                         };
	
	f_ime_msg  = (UBYTE*) "Get_PinYin: passing valid max numeric number";
    f_ime_ret  = Ime_GetPinYin(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv13, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}

/* GetChineseChar API Testing*/
static void GetChineseCharTC1(void)
{
    slim_char *argv1[] = {
                           (slim_char *)"the"
                         };

    f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, -5, argv1, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC2(void)
{
    slim_char *argv2[] = {
                           (slim_char *)"IME"
                         };
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv2, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC3(void)
{
    slim_char *argv3[] = {
                           (slim_char *)"78shuang@#"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv3, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC4(void)
{
    slim_char *argv4[] = {
                           (slim_char *)"717171"
                         };
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv4, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC5(void)
{
    slim_char *argv5[] = {
                           (slim_char *)"78"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv5, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC6(void)
{
    slim_char *argv6[] = {
                           (slim_char *)"SHUANG"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv6, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC7(void)
{
    slim_char *argv7[] = {
                           (slim_char *)"gon"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing invalid pinyin character boundary value check";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv7, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType != SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_false);
}
static void GetChineseCharTC8(void)
{
    slim_char *argv8[] = {
                           (slim_char *)"shuan"
                         };		
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv8, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC9(void)
{
    slim_char *argv9[] = {
                           (slim_char *)"shuang"
                         };		
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv9, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC10(void)
{
    slim_char *argv10[] = {
                           (slim_char *)"zhuan"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv10, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC11(void)
{
    slim_char *argv11[] = {
                           (slim_char *)"zhuang"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv11, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC12(void)
{
    slim_char *argv12[] = {
                           (slim_char *)"teng"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv12, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC13(void)
{
    slim_char *argv13[] = {
                           (slim_char *)"tong"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv13, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC14(void)
{
    slim_char *argv14[] = {
                           (slim_char *)"pu"
                         };		
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv14, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC15(void)
{
    slim_char *argv15[] = {
                           (slim_char *)"tan"
                         };		
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv15, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC16(void)
{
    slim_char *argv16[] = {
                           (slim_char *)"ai"
                         };		
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv16, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC17(void)
{
    slim_char *argv17[] = {
                           (slim_char *)"ang"
                         };	
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance,&f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv17, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC18(void)
{
    slim_char *argv18[] = {
                           (slim_char *)"beng"
                         };		
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv18, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}
static void GetChineseCharTC19(void)
{
    slim_char *argv19[] = {
                           (slim_char *)"qiang"
                         };
	
	f_ime_msg  = (UBYTE*) "GetChineseChar: passing valid inputs";
    f_ime_ret  = Ime_GetChineseChar(g_ime_in_instance, &f_ime_in_obj_info,
        &f_ime_in_method_info, 1, argv19, &g_ime_f_result);
    f_result  = ((g_ime_f_result.uString.fType == SLIM_NDC_VALUE_TYPE_STRING));
	CU_ASSERT_EQUAL(f_result, slim_true);
}

/*PinyinArray API Testing*/
static void PinyinArrayTC1(void) 
 {  
	UBYTE *out_str      = NULL; 
		
	f_ime_msg  = (UBYTE*) "PinyinArray: passing NULL and 0"; 
	out_str    = ComputePinyinArray(NULL, 0); 
	CU_ASSERT_EQUAL(out_str, slim_nil);
  } 
 #endif /* CUNIT_FRAME_WORK  */
