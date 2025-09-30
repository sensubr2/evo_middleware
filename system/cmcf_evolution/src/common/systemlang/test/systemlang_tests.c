/*
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

FILE:          systemlang_tests.c

DESCRIPTION:   CUnit tests for the SYSTEMLANG library
*/

#include <stdint.h>
#include <stdbool.h>
#include <Automated.h>

#ifdef PLATFORM_PHI_STM_ST20_OS20_GNS_01
#include <nds/xstd.h>
#include <nds/xstore.h>
#endif /* PLATFORM_PHI_STM_ST20_OS20_GNS_01 */

#include "systemlang.h"
#include "system_common.h"

/* SYSTEMLANG_ISO639 values */
#define TEST_SYSTEMLANG_ISO639_ENG      (0x19A4u) /**< SYSTEMLANG_ISO639 value for English */
#define TEST_SYSTEMLANG_ISO639_GER      (0x4486u) /**< SYSTEMLANG_ISO639 value for German */
#define TEST_SYSTEMLANG_ISO639_WEL      (0x2C96u) /**< SYSTEMLANG_ISO639 value for Welch */
#define TEST_SYSTEMLANG_ISO639_DUT      (0x4E83u) /**< SYSTEMLANG_ISO639 value for Dutch */
#define TEST_SYSTEMLANG_ISO639_FRE      (0x1225u) /**< SYSTEMLANG_ISO639 value for French */

#define TEST_SYSTEMLANG_ISO639_TST      (0x4E53u) /**< This is not a valid language code */

/*Prototypes*/
static int init_suite_systemlang(void);
static int clean_suite_systemlang(void);
int systemlang_test_main(void);

typedef struct CU_test_struct

{
    const char* strName;
    CU_TestFunc pTestFunc;
} CU_test;



/**
 * @brief Tests the function SYSTEMLANG_Set()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL destination
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_0
  *  \li \b REQUIREMENTS 193259
  *  @endif
  *
 */
static void test_SYSTEMLANG_Set_NULL_dest(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *dest = NULL;

    status = SYSTEMLANG_Set(dest, SYSTEMLANG_ISO639_ENGLISH);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Set()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL source
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_1
  *  \li \b REQUIREMENTS 193259
  *  @endif
  *
 */
static void test_SYSTEMLANG_Set_NULL_src(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *src = NULL;
    SYSTEMLANG_ISO639 dest;

    status = SYSTEMLANG_Set(&dest, src);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Set()
 *        expecting SYSTEMLANG_STATUS_OK for free text
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_2
  *  \li \b REQUIREMENTS 193259
  *  @endif
  *
 */
static void test_SYSTEMLANG_Set_free_text(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language1;
    SYSTEMLANG_ISO639 language2;

    status = SYSTEMLANG_MapIso639((uint8_t *)"some random text", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    status = SYSTEMLANG_MapIso639((uint8_t *)"som", &language2);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, language2);
}

/**
 * @brief Tests the function SYSTEMLANG_Set()
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_3
  *  \li \b REQUIREMENTS 193259 193262 193264 193265
  *  @endif
  *
 */
static void test_SYSTEMLANG_Set_correct_operation(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 dest;

    status = SYSTEMLANG_Set(&dest, SYSTEMLANG_ISO639_ENGLISH);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(dest, TEST_SYSTEMLANG_ISO639_ENG);

    status = SYSTEMLANG_Set(&dest, SYSTEMLANG_ISO639_ANY);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(dest, SYSTEMLANG_ANY);

    status = SYSTEMLANG_Set(&dest, SYSTEMLANG_ISO639_NONE);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(dest, SYSTEMLANG_NONE);
}

/**
 * @brief Tests the function SYSTEMLANG_Compare()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL Language 1
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_4
  *  \li \b REQUIREMENTS 193258
  *  @endif
  *
 */
static void test_SYSTEMLANG_Compare_NULL_language1(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *language1 = NULL;
    bool result;

    status = SYSTEMLANG_Compare(language1, SYSTEMLANG_ISO639_ENGLISH, &result);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Compare()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL Language 2
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_5
  *  \li \b REQUIREMENTS 193258
  *  @endif
  *
 */
static void test_SYSTEMLANG_Compare_NULL_language2(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *language2 = NULL;
    bool result;

    status = SYSTEMLANG_Compare(SYSTEMLANG_ISO639_ENGLISH, language2, &result);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Compare()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL result
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_6
  *  \li \b REQUIREMENTS 193258
  *  @endif
  *
 */
static void test_SYSTEMLANG_Compare_NULL_result(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    bool *result = NULL;

    status = SYSTEMLANG_Compare(SYSTEMLANG_ISO639_ENGLISH, SYSTEMLANG_ISO639_ENGLISH, result);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Compare()
 *        expecting SYSTEMLANG_STATUS_OK for correct match operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_7
  *  \li \b REQUIREMENTS 193258 193262
  *  @endif
  *
 */
static void test_SYSTEMLANG_Compare_correct_operation_equal(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language1;
    bool result;

    language1 = TEST_SYSTEMLANG_ISO639_ENG;
    status = SYSTEMLANG_Compare(&language1, SYSTEMLANG_ISO639_ENGLISH, &result);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(result, true);
}

/**
 * @brief Tests the function SYSTEMLANG_Compare()
 *        expecting SYSTEMLANG_STATUS_OK for correct no-match operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_8
  *  \li \b REQUIREMENTS 193258 193262
  *  @endif
  *
 */
static void test_SYSTEMLANG_Compare_correct_operation_not_equal(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language1;
    bool result;

    memcpy(&language1, SYSTEMLANG_ISO639_ENGLISH, sizeof(SYSTEMLANG_ISO639));
    status = SYSTEMLANG_Compare(&language1, SYSTEMLANG_ISO639_FRENCH, &result);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(result, false);
}

/**
 * @brief Tests the function SYSTEMLANG_Serialize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL buffer
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_9
  *  \li \b REQUIREMENTS 193260
  *  @endif
  *
 */
static void test_SYSTEMLANG_Serialize_NULL_buffer(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint8_t *buffer = NULL;
    int size;

    status = SYSTEMLANG_Serialize(SYSTEMLANG_ISO639_ENGLISH, buffer, &size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Serialize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL size
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_10
  *  \li \b REQUIREMENTS 193260
  *  @endif
  *
 */
static void test_SYSTEMLANG_Serialize_NULL_size(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint8_t buffer[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];
    int *size = NULL;

    status = SYSTEMLANG_Serialize(SYSTEMLANG_ISO639_ENGLISH, buffer, size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_Serialize()
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_11
  *  \li \b REQUIREMENTS 193260
  *  @endif
  *
 */
static void test_SYSTEMLANG_Serialize_correct_operation(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint8_t buffer[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];
    int size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
    uint8_t result_expected[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];

    status = SYSTEMLANG_Serialize(SYSTEMLANG_ISO639_ENGLISH, buffer, &size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(size, SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE);

    result_expected[0] = 0xA4u;
    result_expected[1] = 0x19u;
    CU_ASSERT_NSTRING_EQUAL(result_expected, buffer, size);
}

/**
 * @brief Tests the function SYSTEMLANG_DeSerialize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL buffer
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_12
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_DeSerialize_NULL_buffer(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language;
    uint8_t *buffer = NULL;
    int size;

    status = SYSTEMLANG_DeSerialize(buffer, &language, &size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_DeSerialize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL size
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_13
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_DeSerialize_NULL_size(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language;
    uint8_t buffer[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];
    int *size = NULL;


    status = SYSTEMLANG_DeSerialize(buffer, &language, size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_DeSerialize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL Language
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_14
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_DeSerialize_NULL_language(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *language = NULL;
    uint8_t buffer[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];
    int size;

    status = SYSTEMLANG_DeSerialize(buffer, language, &size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_DeSerialize()
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_15
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_DeSerialize_correct_operation(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language;
    uint8_t buffer[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];
    int size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
    SYSTEMLANG_ISO639 language2;

    buffer[0] = 0xA4u;
    buffer[1] = 0x19u;
    status = SYSTEMLANG_DeSerialize(buffer, &language, &size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    status = SYSTEMLANG_MapIso639((uint8_t*)"eng", &language2);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language, language2);
    CU_ASSERT_EQUAL(size, SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE);
}

/**
 * @brief Tests the function SYSTEMLANG_DebugName()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL language
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_16
  *  \li \b REQUIREMENTS 193263
  *  @endif
  *
 */
static void test_SYSTEMLANG_DebugName_NULL_language(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *language = NULL;
    char *name;

    status = SYSTEMLANG_DebugName(language, &name);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_DebugName()
 *        expecting SYSTEMLANG_STATUS_OK for correct Lang Code operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_18
  *  \li \b REQUIREMENTS 193257 193263
  *  @endif
  *
 */
static void test_SYSTEMLANG_DebugName_correct_operation(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    char *name;

    status = SYSTEMLANG_DebugName(SYSTEMLANG_ISO639_ENGLISH, &name);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    /* check that the result is an empty string by comparing
       the first character with '\0' */
    CU_ASSERT_EQUAL(name[0], '\0');
}

/**
 * @brief Tests the function SYSTEMLANG_GetSerializedSize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL Language 1
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_19
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_GetSerializedSize_null_params_bad_size(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *language1 = NULL;

    status = SYSTEMLANG_GetSerializedSize(language1, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_GetSerializedSize()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for invalid Language
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_20
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_GetSerializedSize_null_params_bad_language(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language;

    status = SYSTEMLANG_Set(&language, SYSTEMLANG_ISO639_ENGLISH);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);

    status = SYSTEMLANG_GetSerializedSize(&language, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_GetSerializedSize()
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_21
  *  \li \b REQUIREMENTS 193261
  *  @endif
  *
 */
static void test_SYSTEMLANG_GetSerializedSize_correct_operation(void)
{
    int ii;
    SYSTEM_STATUS status;
    uint8_t buffer[SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE];
    int reported_serialized_size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
    int predicted_serialized_size = 0;
    int actual_serialized_size = 0;
    SYSTEMLANG_ISO639 language;

    status = SYSTEMLANG_Set(&language, SYSTEMLANG_ISO639_ENGLISH);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);

    status = SYSTEMLANG_GetSerializedSize(&language, &predicted_serialized_size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);

    memset(buffer, 0xFF, (size_t)SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE);

    status = SYSTEMLANG_Serialize(&language, buffer, &reported_serialized_size);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(reported_serialized_size, predicted_serialized_size);

    /*
     * we are hoping here that the serialized data will set the associated
     * byte to something other than 0xFF, we then count the bytes until we
     * see an 0xFF.
     */

    for(ii = 0; ii < SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE; ii++)
    {
        if(buffer[ii] != 0xFFu)
        {
            actual_serialized_size++;
        }
        else
        {
            break;
        }
    }

    CU_ASSERT_EQUAL(actual_serialized_size, predicted_serialized_size);
}

/**
 * @brief Tests the function SYSTEMLANG_MapIso639()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for invalid Language
 */
static void test_SYSTEMLANG_MapIso639_null_params_bad_language(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 *language1 = NULL;

    status = SYSTEMLANG_MapIso639((uint8_t*)"eng", language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_MapIso639()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for invalid Language
 */
static void test_SYSTEMLANG_MapIso639_bad_language(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language1;

    /* Both these tests should return SYSTEMLANG_STATUS_INVALIDPARAM as at least
       one character of the language is not in the range 'a'-'z'. */

    /* '`' is the ASCII character preceding 'a' */
    status = SYSTEMLANG_MapIso639((uint8_t*)"`ng", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);

    /* '}' is the ASCII character following 'z' */
    status = SYSTEMLANG_MapIso639((uint8_t*)"en}", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_MapIso639()
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
 */
static void test_SYSTEMLANG_MapIso639_correct_operation(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language1;

    status = SYSTEMLANG_MapIso639((uint8_t*)"eng", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_ENG);

    status = SYSTEMLANG_MapIso639((uint8_t*)"ENG", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_ENG);

    /* "tst" is not a valid language code, however this function should not
       validate beyond checking the character's range. */
    status = SYSTEMLANG_MapIso639((uint8_t*)"tst", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_TST);
}

/**
 * @brief Tests the function SYSTEMLANG_MapIso639()
 *        with alternative ISO639-2 coding:
 *         - "deu" is also valid for German ("ger")
 *         - "cym" is also valid for Welsh ("wel")
 *         - "nld" is also valid for Dutch ("dut")
 *         - "fra" is also valid for French ("fre")
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
 */
static void test_SYSTEMLANG_MapIso639_alternative_coding(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639 language1;

    status = SYSTEMLANG_MapIso639((uint8_t*)"ger", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_GER);

    status = SYSTEMLANG_MapIso639((uint8_t*)"deu", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_GER);

    status = SYSTEMLANG_MapIso639((uint8_t*)"wel", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_WEL);

    status = SYSTEMLANG_MapIso639((uint8_t*)"cym", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_WEL);

    status = SYSTEMLANG_MapIso639((uint8_t*)"dut", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_DUT);

    status = SYSTEMLANG_MapIso639((uint8_t*)"nld", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_DUT);

    status = SYSTEMLANG_MapIso639((uint8_t*)"fre", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_FRE);

    status = SYSTEMLANG_MapIso639((uint8_t*)"fra", &language1);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_EQUAL(language1, TEST_SYSTEMLANG_ISO639_FRE);
}

/**
 * @brief Tests the function SYSTEMLANG_GetIso639Code()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for NULL code parameter pointer
 */
static void test_SYSTEMLANG_GetIso639Code_null_code(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;

    status = SYSTEMLANG_GetIso639Code(SYSTEMLANG_ANY, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_GetIso639Code()
 *        expecting SYSTEMLANG_STATUS_INVALIDPARAM for invalid language code
 */
static void test_SYSTEMLANG_GetIso639Code_bad_code(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639_CODE iso639;

    /* Should return SYSTEMLANG_STATUS_INVALIDPARAM as the decoded language is
       "en{". The last encoded characer not in the range 'a'-'z' */
    status = SYSTEMLANG_GetIso639Code(0x11BAu, &iso639);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_INVALIDPARAM);
}

/**
 * @brief Tests the function SYSTEMLANG_GetIso639Code()
 *        expecting SYSTEMLANG_STATUS_OK for correct operation
 */
static void test_SYSTEMLANG_GetIso639Code_correct_operation(void)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMLANG_ISO639_CODE iso639;

    status = SYSTEMLANG_GetIso639Code(SYSTEMLANG_ANY, &iso639);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_NSTRING_EQUAL((char*)iso639.code, "***", 3);

    status = SYSTEMLANG_GetIso639Code(SYSTEMLANG_NONE, &iso639);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_NSTRING_EQUAL((char*)iso639.code, "   ", 3);

    status = SYSTEMLANG_GetIso639Code(TEST_SYSTEMLANG_ISO639_ENG, &iso639);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_NSTRING_EQUAL((char*)iso639.code, "eng", 3);

    /* This is an invalid value, but the function should still convert it to an
       ISO639-2 code. */
    status = SYSTEMLANG_GetIso639Code(TEST_SYSTEMLANG_ISO639_TST, &iso639);
    CU_ASSERT_EQUAL(status, SYSTEMLANG_STATUS_OK);
    CU_ASSERT_NSTRING_EQUAL((char*)iso639.code, "tst", 3);
}



/* Add the tests to the System Language Test Suite */
SYSTEM_STATUS add_system_lang_tests(CU_pSuite pSuite_use_cases_system_lang)
{
    SYSTEM_STATUS   status = SYSTEMLANG_STATUS_OK;
    uint32_t        test_num;
    const CU_test   test_funcs[] =
    {
        {"SYSTEMLANG_Set_NULL_dest",                                test_SYSTEMLANG_Set_NULL_dest},
        {"SYSTEMLANG_Set_NULL_src",                                 test_SYSTEMLANG_Set_NULL_src},
        {"SYSTEMLANG_Set_free_text",                                test_SYSTEMLANG_Set_free_text},
        {"SYSTEMLANG_Set_correct_operation",                        test_SYSTEMLANG_Set_correct_operation},

        {"SYSTEMLANG_Compare_NULL_language1",                       test_SYSTEMLANG_Compare_NULL_language1},
        {"SYSTEMLANG_Compare_NULL_language2",                       test_SYSTEMLANG_Compare_NULL_language2},
        {"SYSTEMLANG_Compare_NULL_result",                          test_SYSTEMLANG_Compare_NULL_result},
        {"SYSTEMLANG_Compare_correct_operation_equal",              test_SYSTEMLANG_Compare_correct_operation_equal},
        {"SYSTEMLANG_Compare_correct_operation_not_equal",          test_SYSTEMLANG_Compare_correct_operation_not_equal},

        {"SYSTEMLANG_Serialize_NULL_buffer",                        test_SYSTEMLANG_Serialize_NULL_buffer},
        {"SYSTEMLANG_Serialize_NULL_size",                          test_SYSTEMLANG_Serialize_NULL_size},
        {"SYSTEMLANG_Serialize_correct_operation",                  test_SYSTEMLANG_Serialize_correct_operation},

        {"SYSTEMLANG_DeSerialize_NULL_buffer",                      test_SYSTEMLANG_DeSerialize_NULL_buffer},
        {"SYSTEMLANG_DeSerialize_NULL_size",                        test_SYSTEMLANG_DeSerialize_NULL_size},
        {"SYSTEMLANG_DeSerialize_NULL_language",                    test_SYSTEMLANG_DeSerialize_NULL_language},
        {"SYSTEMLANG_DeSerialize_correct_operation",                test_SYSTEMLANG_DeSerialize_correct_operation},

        {"SYSTEMLANG_DebugName_NULL_language",                      test_SYSTEMLANG_DebugName_NULL_language},
        {"SYSTEMLANG_DebugName_correct_operation",                  test_SYSTEMLANG_DebugName_correct_operation},

        {"SYSTEMLANG_GetSerializedSize_null_params_bad_size",       test_SYSTEMLANG_GetSerializedSize_null_params_bad_size},
        {"SYSTEMLANG_GetSerializedSize_null_params_bad_language",   test_SYSTEMLANG_GetSerializedSize_null_params_bad_language},
        {"SYSTEMLANG_GetSerializedSize_correct_operation",          test_SYSTEMLANG_GetSerializedSize_correct_operation},

        {"SYSTEMLANG_MapIso639_null_params_bad_language",           test_SYSTEMLANG_MapIso639_null_params_bad_language},
        {"SYSTEMLANG_MapIso639_bad_language",                       test_SYSTEMLANG_MapIso639_bad_language},
        {"SYSTEMLANG_MapIso639_correct_operation",                  test_SYSTEMLANG_MapIso639_correct_operation},
        {"SYSTEMLANG_MapIso639_alternative_coding",                 test_SYSTEMLANG_MapIso639_alternative_coding},

        {"SYSTEMLANG_GetIso639Code_null_code",                      test_SYSTEMLANG_GetIso639Code_null_code},
        {"SYSTEMLANG_GetIso639Code_bad_code",                       test_SYSTEMLANG_GetIso639Code_bad_code},
        {"SYSTEMLANG_GetIso639Code_correct_operation",              test_SYSTEMLANG_GetIso639Code_correct_operation}
    };

    for(test_num = 0u; test_num < (sizeof(test_funcs) / sizeof(test_funcs[0])); test_num++)
    {
        if (CU_add_test(pSuite_use_cases_system_lang,
                        test_funcs[test_num].strName,
                        test_funcs[test_num].pTestFunc) == NULL)
        {
            printf("ERROR: add_system_lang_tests() Failed to add test %u \"%s\"\n",
                    test_num, test_funcs[test_num].strName);
            status = SYSTEMLANG_STATUS_INVALIDPARAM;
            break;
        }
    }

    return status;
}

#ifdef PLATFORM_PHI_STM_ST20_OS20_GNS_01
/* In order to be able to get to the cuit results on the PHI_STM_ST20_OS20_GNS_01 (ST 5100) platform
   we need to mount a specific file system called mhplugfs in the /mnt directory, and to use this
   location to write the results to. */
static int mount_cunit_results_area_for_PHI_STM_ST20_OS20_GNS_01(void)
{
    int ret;
    XStorePartitionInfo x_partition_info;
    XStoreMountPoint    x_mount_point;

    if(mkdir("/mnt/plugfs", 0777) < 0)
    {
        printf("mkdir /mnt/plugfs FAILED\n");
    }
    x_partition_info.device.name = "";
    x_partition_info.device.length = 0;
    x_partition_info.type = XSTORE_FS_MHPLUGFS;
    memset(x_mount_point, 0, _POSIX_PATH_MAX);
    strncpy(x_mount_point,"/mnt/plugfs",strlen("/mnt/plugfs"));
    if (xstore_mount_partition(x_mount_point, &x_partition_info, 0, NULL ) < 0)
    {
        printf("xstore_mount_partition failed\n");
        return(-1);
    }
    CU_set_output_filename("/mnt/plugfs/SYSTEMLANG_Tests");   /* .xml appended automagically */
    return 0;
}
#endif /* PLATFORM_PHI_STM_ST20_OS20_GNS_01 */


/****************************************************************
   The suite initialisation function.
   Returns zero on success, non-zero otherwise.
 ****************************************************************/
static int init_suite_systemlang(void)
{
    return 0;
}


/****************************************************************
   The suite cleanup function.
   Returns zero on success, non-zero otherwise.
 ****************************************************************/
static int clean_suite_systemlang(void)
{
    return 0;
}


/******************************************************************************
 Function:      main
 Description:   Kicks off the CUnit tests.
                Calls the appropriate tests to run.
                Either one or multiple tests may be run.
 ******************************************************************************/
int systemlang_test_main(void)
{
    CU_pSuite pSuite_systemlang_tests = NULL; /* Test Suite for SIM RRP code */
    CU_ErrorCode ret = CUE_NOREGISTRY;
    CU_ErrorCode status;

    /* initialize the CUnit test registry */
    if (CU_initialize_registry() == CUE_SUCCESS)
    {

#ifdef PLATFORM_PHI_STM_ST20_OS20_GNS_01
        if (mount_cunit_results_area_for_PHI_STM_ST20_OS20_GNS_01() == 0)
#endif /* PLATFORM_PHI_STM_ST20_OS20_GNS_01 */
        {
            pSuite_systemlang_tests = CU_add_suite("Tests for the SYSTEMLANG library",
                                                   init_suite_systemlang,
                                                   clean_suite_systemlang);

            if ((pSuite_systemlang_tests != NULL))
            {

                /* Add tests to the test suites */
                if((add_system_lang_tests(pSuite_systemlang_tests) == SYSTEMLANG_STATUS_OK))
                {
#ifdef CUNIT_USE_BASIC
                    ret = CU_basic_run_tests();
#else                    
                    CU_automated_run_tests();
                    ret = CU_list_tests_to_file();
#endif /* CUNIT_USE_BASIC */

                    if(ret != CUE_SUCCESS)
                    {
                        printf("CU_list_tests_to_file() returned Error Code: %d\n", ret);
                    }

                    CU_cleanup_registry();                    
                }
                else
                {
                    ret = CU_get_error();
                    CU_cleanup_registry();                    
                }
            }
            else
            {               
               ret = CU_get_error();
               CU_cleanup_registry();
            }
        }
    }

    return (int)ret;
}
