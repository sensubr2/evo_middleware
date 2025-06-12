#include "UserCallLoggerTest.h"

#include "UserCallLogger.h"
#include "ABRBridgeCommon.h"

#include "GtestHelper.h"

#ifdef ABR_ENABLE_LOGGING
// paramToStr is only defined if logging is enabled
namespace abr {

    // Test that char sized values are printed as numbers
    TEST_F(UserCallLoggerTest, paramToStr_Numbers8) {
        porting::uint8_t val = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(val));
        val = 255;
        EXPECT_EQ(porting::string("255"), paramToStr(val));

        signed char sval = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(sval));
        sval = 127;
        EXPECT_EQ(porting::string("127"), paramToStr(sval));
        sval = -1;
        EXPECT_EQ(porting::string("-1"), paramToStr(sval));
    }
    
    // Test that 16-bit values are printed as numbers
    TEST_F(UserCallLoggerTest, paramToStr_Numbers16) {
        porting::uint16_t val = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(val));
        val = 0xFFFF;
        EXPECT_EQ(porting::string("65535"), paramToStr(val));

        short sval = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(sval));
        sval = 32767;
        EXPECT_EQ(porting::string("32767"), paramToStr(sval));
        sval = -1;
        EXPECT_EQ(porting::string("-1"), paramToStr(sval));

        porting::uint16_t* val_ptr = &val;
        porting::string stack_ptr = paramToStr(static_cast<void*>(val_ptr));
        porting::string message = stack_ptr + " (*" + stack_ptr + "=" + paramToStr(val) + ")";
        EXPECT_EQ(message, paramToStr(val_ptr));
    }
    // Test that 32-bit values are printed as numbers
    TEST_F(UserCallLoggerTest, paramToStr_Numbers32) {
        porting::uint32_t val = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(val));
        val = 0xFFFFFFFF;
        EXPECT_EQ(porting::string("4294967295"), paramToStr(val));

        int sval = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(sval));
        sval = 2147483647;
        EXPECT_EQ(porting::string("2147483647"), paramToStr(sval));
        sval = -1;
        EXPECT_EQ(porting::string("-1"), paramToStr(sval));

        porting::uint32_t* val_ptr = &val;
        porting::string stack_ptr = paramToStr(static_cast<void*>(val_ptr));
        porting::string message = stack_ptr + " (*" + stack_ptr + "=" + paramToStr(val) + ")";
        EXPECT_EQ(message, paramToStr(val_ptr));
    }
    // Test that 64-bit values are printed as numbers, but unsigned 64 bit numbers are printed as hex
    TEST_F(UserCallLoggerTest, paramToStr_Numbers64) {
        porting::uint64_t val = 0;
        EXPECT_EQ(porting::string("0x0000000000000000"), paramToStr(val));
        val = 0xFFFFFFFFFFFFFFFFULL;
        EXPECT_EQ(porting::string("0xffffffffffffffff"), paramToStr(val));

        porting::int64_t sval = 0;
        EXPECT_EQ(porting::string("0"), paramToStr(sval));
        sval = 9223372036854775807LL;
        EXPECT_EQ(porting::string("9223372036854775807"), paramToStr(sval));
        sval = -1;
        EXPECT_EQ(porting::string("-1"), paramToStr(sval));

        porting::uint64_t* val_ptr = &val;
        porting::string stack_ptr = paramToStr(static_cast<void*>(val_ptr));
        porting::string message = stack_ptr + " (*" + stack_ptr + "=" + paramToStr(val) + ")";
        EXPECT_EQ(message, paramToStr(val_ptr));
    }
    TEST_F(UserCallLoggerTest, paramToStr_NumbersLong) {
        unsigned long val = 0;
        if(sizeof(long) == sizeof(int)) {
            EXPECT_EQ(porting::string("0"), paramToStr(val));
            val = 0xFFFFFFFF;
            EXPECT_EQ(porting::string("4294967295"), paramToStr(val));

            long sval = 0;
            EXPECT_EQ(porting::string("0"), paramToStr(sval));
            sval = 2147483647;
            EXPECT_EQ(porting::string("2147483647"), paramToStr(sval));
            sval = -1;
            EXPECT_EQ(porting::string("-1"), paramToStr(sval));
        }
        unsigned long* val_ptr = &val;
        porting::string stack_ptr = paramToStr(static_cast<void*>(val_ptr));
        porting::string message = stack_ptr + " (*" + stack_ptr + "=" + paramToStr(val) + ")";
        EXPECT_EQ(message, paramToStr(val_ptr));
    }
    TEST_F(UserCallLoggerTest, paramToStr_NumbersLongLong) {
        if(!detail::IsSameType<unsigned long long, porting::uint64_t>::VALUE) {
            unsigned long long val = 0;
            EXPECT_EQ(porting::string("0"), paramToStr(val));
            val = 0xFFFFFFFFFFFFFFFFULL;
            EXPECT_EQ(porting::string("18446744073709551615"), paramToStr(val));

            long long sval = 0;
            EXPECT_EQ(porting::string("0"), paramToStr(sval));
            sval = 9223372036854775807LL;
            EXPECT_EQ(porting::string("9223372036854775807"), paramToStr(sval));
            sval = -1;
            EXPECT_EQ(porting::string("-1"), paramToStr(sval));
        }
    }
    
    // Test that char* pointers are printed as void pointers
    TEST_F(UserCallLoggerTest, paramToStr_CharPointers) {
        char *test_c = NULL;
        unsigned char *test_uc = NULL;
        signed char *test_sc = NULL;

        porting::string null_ptr = paramToStr(static_cast<void*>(NULL));
        EXPECT_EQ(null_ptr, paramToStr(test_c));
        EXPECT_EQ(null_ptr, paramToStr(test_uc));
        EXPECT_EQ(null_ptr, paramToStr(test_sc));

        char buff[20] = "Hello World!";
        porting::string stack_ptr = paramToStr(static_cast<void*>(buff));
        EXPECT_EQ(stack_ptr, paramToStr(reinterpret_cast<char*>(buff)));
        EXPECT_EQ(stack_ptr, paramToStr(reinterpret_cast<unsigned char*>(buff)));
        EXPECT_EQ(stack_ptr, paramToStr(reinterpret_cast<signed char*>(buff)));

        porting::string string_ptr = stack_ptr + " (*" + stack_ptr + "=\"" + buff + "\")";
        EXPECT_EQ(string_ptr, paramToStr(LogCharPtrAsString(buff)));
    }
    
    // Test that char** pointers are printed as dereferenced values
    TEST_F(UserCallLoggerTest, paramToStr_IndirectPointers) {
        char buff[20] = "Hello World!";
        char *test_c = reinterpret_cast<char*>(buff);
        char **test_c2 = &test_c;

        porting::string stack_ptr = paramToStr(static_cast<void*>(test_c2));
        porting::string message = stack_ptr + " (*" + stack_ptr + "=" + paramToStr(static_cast<void*>(test_c)) + ")";
        EXPECT_EQ(message, paramToStr(reinterpret_cast<char**>(test_c2)));
        EXPECT_EQ(message, paramToStr(reinterpret_cast<unsigned char**>(test_c2)));
        EXPECT_EQ(message, paramToStr(reinterpret_cast<signed char**>(test_c2)));
    }
    
    // Test that porting::string objects are printed in quotes
    TEST_F(UserCallLoggerTest, paramToStr_string) {
        porting::string message;
        EXPECT_EQ(porting::string("\"\""), paramToStr(message));
        message = " ";
        EXPECT_EQ(porting::string("\" \""), paramToStr(message));
        message = "Hello World!";
        EXPECT_EQ(porting::string("\"Hello World!\""), paramToStr(message));
        message = "";
        EXPECT_EQ(porting::string("\"\""), paramToStr(message));
    }
    // Test that const porting::string objects are printed in quotes
    TEST_F(UserCallLoggerTest, paramToStr_conststring) {
        {
            const porting::string message;
            EXPECT_EQ(porting::string("\"\""), paramToStr(message));
        }
        {
            const porting::string message = " ";
            EXPECT_EQ(porting::string("\" \""), paramToStr(message));
        }
        {
            const porting::string message = "Hello World!";
            EXPECT_EQ(porting::string("\"Hello World!\""), paramToStr(message));

        }
        {
            const porting::string message = "";
            EXPECT_EQ(porting::string("\"\""), paramToStr(message));
        }
    }

    // logging implementation to catch log messages
    struct TestLog {
    public:
        /// Static string for user call log prefixes.
        static const char *const m_logPrefix;

        /**
        * Log a message at user call log level.
        * @param logMessage The log message to log.
        */
        void doLog(abr::porting::string logMessage) const {
            logMessages.push_back(logMessage);
        }

        static porting::vector<porting::string> logMessages;
    };
    const char *const TestLog::m_logPrefix = "test";
    porting::vector<porting::string> TestLog::logMessages;

    typedef CallLogger<TestLog> TestLogger;
    
    // Test that CallLogger generates the expected output with no parameters
    TEST_F(UserCallLoggerTest, callLogger_noParam) {
        {
            TestLogger test("noParam");
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test noParam()"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call noParam completed"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with no parameters and a return value
    TEST_F(UserCallLoggerTest, callLogger_noParam_return) {
        {
            TestLogger test("noParam");
            test.returnValue(0);
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test noParam()"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call noParam completed (return=0)"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with one parameter
    TEST_F(UserCallLoggerTest, callLogger_oneParam_int) {
        {
            TestLogger test("oneParam", 1);
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test oneParam(1)"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call oneParam completed"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with one parameter passed by reference
    TEST_F(UserCallLoggerTest, callLogger_oneParam_intref) {
        {
            int val = 1;
            TestLogger test("oneParam", OutParam("outParam", val));
            val = 2;
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test oneParam(outParam=1)"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call oneParam completed (outParam=2)"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with one string parameter
    TEST_F(UserCallLoggerTest, callLogger_oneParam_str) {
        {
            porting::string message = "Hello";
            TestLogger test("oneParam", message);
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test oneParam(\"Hello\")"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call oneParam completed"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with one parameter and a return value
    TEST_F(UserCallLoggerTest, callLogger_oneParam_return) {
        {
            TestLogger test("oneParam", 1);
            test.returnValue(0);
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test oneParam(1)"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call oneParam completed (return=0)"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with two parameters
    TEST_F(UserCallLoggerTest, callLogger_twoParam_int) {
        {
            TestLogger test("twoParam", 1, 2);
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test twoParam(1, 2)"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call twoParam completed"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with two parameters and a return value
    TEST_F(UserCallLoggerTest, callLogger_twoParam_return) {
        {
            TestLogger test("twoParam", 1, 2);
            test.returnValue(0);
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test twoParam(1, 2)"), TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call twoParam completed (return=0)"), TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with one parameter passed by pointer to pointer
    // Note that OutParamWrapper is not used like this in the client, OutParamStr is much more useful
    TEST_F(UserCallLoggerTest, callLogger_oneParam_intptrptr) {
        int testNum = 4;
        const int* val = NULL;
        const int** outval = &val;
        porting::string ptrVal = paramToStr(static_cast<void*>(outval));
        porting::string ptrNullVal = paramToStr(static_cast<void*>(NULL));
        porting::string ptrNumVal = paramToStr(static_cast<void*>(&testNum));
        porting::string numVal = paramToStr(testNum);
        {
            OutParamWrapper<int, false> wrapper("outParam", outval);
            TestLogger test("oneParam", wrapper);
            *outval = &testNum;
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test oneParam(outParam=") + ptrVal + " (*" + ptrVal + "=" + ptrNullVal + "))", TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call oneParam completed (outParam=") + ptrVal + " (*" + ptrVal + "=" + ptrNumVal + " (*" + ptrNumVal + "=" + numVal + ")))", TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    // Test that CallLogger generates the expected output with one parameter passed by pointer to pointer
    TEST_F(UserCallLoggerTest, callLogger_oneParam_strptrptr) {
        const char* testStr = "Hello World";
        const char* val = NULL;
        const char** outval = &val;
        porting::string ptrVal = paramToStr(static_cast<void*>(outval));
        porting::string ptrNullVal = paramToStr(static_cast<void*>(NULL));
        porting::string ptrStrVal = paramToStr(static_cast<const void*>(testStr));
        {
            TestLogger test("oneParam", OutParamStr("outParam", outval));
            *outval = testStr;
        }
        ASSERT_TRUE(!TestLog::logMessages.empty());
        EXPECT_EQ(porting::string("test oneParam(outParam=") + ptrVal + " (*" + ptrVal + "=" + ptrNullVal + "))", TestLog::logMessages[0]);
        EXPECT_EQ(porting::string("Call oneParam completed (outParam=") + ptrVal + " (*" + ptrVal + "=" + ptrStrVal + " (*" + ptrStrVal + "=\"" + testStr + "\")))", TestLog::logMessages[1]);
        TestLog::logMessages.clear();
    }
    
    // Test that paramToStr overrides in ABRSyncBridgeBase.h are working
    TEST_F(UserCallLoggerTest, bridgeTypes) {
        {
            ABR_STATUS s = ABR_STATUS_BANDWIDTH_TOO_LOW;
            EXPECT_EQ(porting::string("ABR_STATUS_BANDWIDTH_TOO_LOW"), paramToStr(s));
        }
        {
            const ABR_STATUS s = ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST;
            EXPECT_EQ(porting::string("ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST"), paramToStr(s));
        }
        {
            ABR_CIRCULAR_BUFFER_ENTRY circularBuffer;
            ABR_CIRCULAR_BUFFER_ENTRY *stackPtr = &circularBuffer;
            porting::string expected = paramToStr(static_cast<void*>(stackPtr));
            EXPECT_EQ(expected, paramToStr(stackPtr));
            
            const ABR_CIRCULAR_BUFFER_ENTRY *constStackPtr = &circularBuffer;
            expected = paramToStr(static_cast<const void*>(constStackPtr));
            EXPECT_EQ(expected, paramToStr(constStackPtr));
        }

    }
};

#endif // ABR_ENABLE_LOGGING
