#include "captrans_test_internal.h"

static int init_captrans_test_suite()
{
    return 0;
}

static int clean_captrans_test_suite()
{
    return 0;
}

CU_TestInfo output_test_suite[] = {
        {"01 Output: FontHandling succeed",  CAPTRANS_OUTPUT_TEST_fontHandlingSucceed},
        {"02 Output: FontHandling fail", CAPTRANS_OUTPUT_TEST_fontHandlingFail},
        {"03 Output: StyleHandling succeed", CAPTRANS_OUTPUT_TEST_styleHandlingSucceed},
        {"04 Output: StyleHandling fail", CAPTRANS_OUTPUT_TEST_styleHandlingFail},
        {"05 Output: cueHandling Succeed", CAPTRANS_OUTPUT_TEST_cueHandlingSucceed},
        {"06 Output: cueHandling fail", CAPTRANS_OUTPUT_TEST_cueHandlingFail},
        {"07 Output: regionHandling Succeed", CAPTRANS_OUTPUT_TEST_regionHandlingSucceed},
        {"08 Output: regionHandling Fail", CAPTRANS_OUTPUT_TEST_regionHandlingFail},
        {"09 Output: data ref count", CAPTRANS_OUTPUT_TEST_DataRefCount},
CU_TEST_INFO_NULL
};

CU_TestInfo util_test_suite[] = {
        {"01 Utils: MPM Status ",  CAPTRANS_UTILS_TEST_MPMStatus},
        {"02 Utils: PNG Encode tests",CAPTRANS_UTILS_TEST_PNGEncode},
        {"03 Utils: Thread Utils",CAPTRANS_UTILS_TEST_ThreadUtils},
        {"04 Utils: Circular buffer ",CAPTRANS_UTILS_TEST_CircularBuffer},
          CU_TEST_INFO_NULL
    };

CU_TestInfo decode_dvb_test_suite[] = {
        {"01 Decode DVB: Init",CAPTRANS_DECODE_DVB_TEST_init},
        {"02 Decode DVB: Simple ",CAPTRANS_DECODE_DVB_TEST_Simple},
        {"03 Decode DVB: InvalidData ",CAPTRANS_DECODE_DVB_TEST_InvalidData},
        {"04 Decode DVB: NegativeTests ",CAPTRANS_DECODE_DVB_TEST_NegativeTests},
CU_TEST_INFO_NULL
};

CU_TestInfo http_test_suite[] = {
    {"01 HTTP Test Single Connection ",CAPTRANS_HTTP_TEST_singleConnection},
    {"02 Test Disconnection ",CAPTRANS_HTTP_TEST_ClientDisconnected},
    {"03 Test Negative cases",CAPTRANS_HTTP_TEST_negative},
CU_TEST_INFO_NULL
};

CU_TestInfo control_test_suite[] = {
    {"01 Connect B4 Start ", CAPTRANS_CONTROL_TEST_ConnectBeforeStart},
    {"02 TESToutOfSequenceCalls",CAPTRANS_CONTROL_TESToutOfSequenceCalls},
    {"03 Test LOCK Problems",CAPTRANS_CONTROL_TESTlockProblems},
  CU_TEST_INFO_NULL
};

CU_TestInfo encode_test_suite[] = {
    {"01 Encode TTML ",CAPTRANS_ENCODER_TTML_TEST_Simple},
    CU_TEST_INFO_NULL
};

CU_TestInfo end2end_test_suite[] = {
    {"01 End2End Init ",CAPTRANS_END2END_TEST_init},
    {"02 End to End ",CAPTRANS_END2END_TEST_Simple_DVB_TTML},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo* get_captrans_util_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Util Test]", init_captrans_test_suite, clean_captrans_test_suite, util_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo* get_captrans_decode_dvb_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Decode DVB Test]", init_captrans_test_suite, clean_captrans_test_suite, decode_dvb_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo* get_captrans_output_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Output Test]", init_captrans_test_suite, clean_captrans_test_suite, output_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo* get_captrans_http_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[HTTP Test]", init_captrans_test_suite, clean_captrans_test_suite, http_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo* get_captrans_end2end_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[END2END Test]", init_captrans_test_suite, clean_captrans_test_suite, end2end_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo* get_captrans_control_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Control Test]", init_captrans_test_suite, clean_captrans_test_suite, control_test_suite};
    return &this_suit_info;
}

CU_SuiteInfo* get_captrans_encode_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Encode Test]", init_captrans_test_suite, clean_captrans_test_suite, encode_test_suite};
    return &this_suit_info;
}