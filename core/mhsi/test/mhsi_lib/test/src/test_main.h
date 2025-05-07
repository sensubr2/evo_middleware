
#ifndef __INC_MHSI_TEST_MAIN_INTERNAL__
#define __INC_MHSI_TEST_MAIN_INTERNAL__

#if 1
#define TEST_DEBUG_PRING(__X__)		printf __X__
#define MHSI_CUNIT_LOG_ERR(__X__)	printf __X__
#define MHSI_CUNIT_LOG_INFO(__X__)	printf __X__
#else
#define TEST_DEBUG_PRING(__X__)
#define MHSI_CUNIT_LOG_ERR(__X__)
#define MHSI_CUNIT_LOG_INFO(__X__)
#endif
#define CU_ASSERT_EQUAL 	/* NOP */
#define CU_ASSERT_PTR_EQUAL /* NOP */
#define CU_ASSERT_NOT_EQUAL /* NOP */

#define TEST_ASSERT_EQUAL(actual, expected)                                 \
    do{                                                                     \
        if((actual) != (expected))                                          \
        {                                                                   \
            TEST_DEBUG_PRING(("TEST_ASSERT_EQUAL: %s:%u\n\tCU_ASSERT_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected)); \
            MHSI_CUNIT_LOG_ERR(("TEST_ASSERT_EQUAL [%s(0x%x), %s(0x%x)] FAILED", #actual, (actual), #expected, (expected))); \
        }                                                                   \
        CU_ASSERT_EQUAL((actual), (expected));                              \
    }while(0)

#define TEST_ASSERT_PTR_EQUAL(actual, expected)                             \
    do{                                                                     \
        if(actual != expected)                                              \
        {                                                                   \
            TEST_DEBUG_PRING(("TEST_ASSERT_PTR_EQUAL: %s:%u\n\tCU_ASSERT_PTR_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected)); \
            MHSI_CUNIT_LOG_INFO(("TEST_ASSERT_PTR_EQUAL:[%s(0x%x), %s(0x%x)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_PTR_EQUAL(actual, expected);                              \
    }while(0)

#define TEST_ASSERT_NOT_EQUAL(actual, expected)                             \
    do{                                                                     \
        if(actual == expected)                                              \
        {                                                                   \
            TEST_DEBUG_PRING(("TEST_ASSERT_NOT_EQUAL: %s:%u\n\tCU_ASSERT_NOT_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected)); \
            MHSI_CUNIT_LOG_ERR(("TEST_ASSERT_NOT_EQUAL:[%s(0x%x), %s(0x%x)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_NOT_EQUAL(actual, expected);                              \
    }while(0)

#define TEST_ASSERT_STRING_EQUAL(actual, expected)                          \
    do{                                                                     \
        if(strcmp((const char*)actual, (const char*)expected) != 0)         \
        {                                                                   \
            TEST_DEBUG_PRING(("TEST_ASSERT_STRING_EQUAL: %s:%u\n\tCU_ASSERT_STRING_EQUAL(%s(%s), %s(%s))\n", __FILE__, __LINE__, #actual, actual, #expected, expected)); \
            MHSI_CUNIT_LOG_INFO(("TEST_ASSERT_STRING_EQUAL:[%s(%s), %s(%s)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_STRING_EQUAL(actual, expected);                           \
    }while(0)

#define TEST_ASSERT_NSTRING_EQUAL(actual, expected, count)                  \
    do{                                                                     \
        if(strncmp((const char*)actual, (const char*)expected, (size_t)count) != 0) \
        {                                                                   \
            TEST_DEBUG_PRING(("TEST_ASSERT_NSTRING_EQUAL: %s:%u\n\tCU_ASSERT_NOT_EQUAL(%s(%s), %s(%s))\n", __FILE__, __LINE__, #actual, actual, #expected, expected)); \
            MHSI_CUNIT_LOG_INFO(("TEST_ASSERT_NSTRING_EQUAL:[%s(%s), %s(%s)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_NSTRING_EQUAL(actual, expected, count);                   \
    }while(0)

#define TEST_PASS(msg)                                                      \
    do                                                                      \
    {                                                                       \
        TEST_DEBUG_PRING(("TEST_PASS: %s:%u\n\tCU_PASS(%s)\n", __FILE__, __LINE__, msg)); \
        MHSI_CUNIT_LOG_INFO(("TEST_PASS:[%s]", msg));                       \
        CU_PASS(msg);                                                       \
    }while(0)

#define TEST_FAIL(msg)                                                      \
    do                                                                      \
    {                                                                       \
        TEST_DEBUG_PRING(("TEST_FAIL: %s:%u\n\tCU_FAIL(%s)\n", __FILE__, __LINE__, msg)); \
        MHSI_CUNIT_LOG_INFO(("TEST_FAIL:[%s]", msg));                       \
        CU_FAIL(msg);                                                       \
    }while(0)

#endif /*__INC_MHSI_TEST_MAIN_INTERNAL__*/
