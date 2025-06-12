#include "PortableObjectsTest.h"
#include "PortableObjects.h"
#include "Base64String.h"

namespace abr {

namespace porting {

TEST_F(PortableObjectsTest, abr_sprintfTest) {
    char buffer[5];
    int result = abr_sprintf(buffer, "%s", "abcd");
    EXPECT_TRUE(result > 0 && result < static_cast<int>(sizeof(buffer))); // abr_sprintf success
    EXPECT_EQ(4, result);

    result = abr_sprintf(buffer, "%s", "abcde");
    EXPECT_FALSE(result > 0 && result < static_cast<int>(sizeof(buffer))); // abr_sprintf failure
    EXPECT_EQ(-1, result);
}

TEST_F(PortableObjectsTest, bytesToHexStringTest) {
    unsigned char buffer[] = { 0x01, 0x03, 0xAB, 0xCD, 0xF1 };
    porting::string output;
    bytesToHexString(buffer, sizeof(buffer), output);
    EXPECT_EQ(porting::string("0103ABCDF1"), output);

    output.clear();
    bytesToHexString(buffer, sizeof(buffer), output, false);
    EXPECT_EQ(porting::string("0103abcdf1"), output);
}

TEST_F(PortableObjectsTest, formatHexTest) {
    unsigned char buffer[] = { 0x01, 0x03, 0xAB, 0xCD, 0xF1 };
    porting::string output = formatHex(buffer, sizeof(buffer));
    EXPECT_EQ(porting::string("0103ABCDF1"), output);
}

TEST_F(PortableObjectsTest, hexStringToBytesTest) {
    unsigned char buffer[] = { 0x01, 0x03, 0xAB, 0xCD, 0xF1 };
    porting::string hexStr("0103ABCDF1");
    porting::vector<unsigned char> convertedBuffer;
    EXPECT_TRUE(hexStringToBytes(hexStr, convertedBuffer));
    EXPECT_EQ(sizeof(buffer), convertedBuffer.size());
    for (size_t i = 0; i < sizeof(buffer) && i < convertedBuffer.size(); ++i) {
        EXPECT_EQ(buffer[i], convertedBuffer[i]);
    }

    convertedBuffer.clear();
    hexStr = "0x0103ABCDF1";
    EXPECT_TRUE(hexStringToBytes(hexStr, convertedBuffer));
    EXPECT_EQ(sizeof(buffer), convertedBuffer.size());
    for (size_t i = 0; i < sizeof(buffer) && i < convertedBuffer.size(); ++i) {
        EXPECT_EQ(buffer[i], convertedBuffer[i]);
    }

    convertedBuffer.clear();
    porting::string invalidStr("0103GBHDF1");
    EXPECT_FALSE(hexStringToBytes(invalidStr, convertedBuffer));
    EXPECT_TRUE(convertedBuffer.empty());
}

TEST_F(PortableObjectsTest, bytesToHexStringRoundTripTest) {
    unsigned char buffer[] = { 0x01, 0x03, 0xAB, 0xCD, 0xF1 };
    porting::vector<unsigned char> convertedBuffer;
    EXPECT_TRUE(hexStringToBytes(formatHex(buffer, sizeof(buffer)), convertedBuffer));
    EXPECT_EQ(sizeof(buffer), convertedBuffer.size());
    for (size_t i = 0; i < sizeof(buffer) && i < convertedBuffer.size(); ++i) {
        EXPECT_EQ(buffer[i], convertedBuffer[i]);
    }
}

TEST_F(PortableObjectsTest, bytesToBase64StringTest) {
    unsigned char buffer[] = { 'f', 'o', 'o', 'b', 'a', 'r' };
    porting::string output;

    // BASE64("")
    output = Base64Encoder::fromArray(buffer, 0);
    EXPECT_EQ(porting::string(""), output);

    // BASE64("f")
    output = Base64Encoder::fromArray(buffer, 1);
    EXPECT_EQ(porting::string("Zg=="), output);

    // BASE64("fo")
    output = Base64Encoder::fromArray(buffer, 2);
    EXPECT_EQ(porting::string("Zm8="), output);

    // BASE64("foo")
    output = Base64Encoder::fromArray(buffer, 3);
    EXPECT_EQ(porting::string("Zm9v"), output);

    // BASE64("foob")
    output = Base64Encoder::fromArray(buffer, 4);
    EXPECT_EQ(porting::string("Zm9vYg=="), output);

    // BASE64("fooba")
    output = Base64Encoder::fromArray(buffer, 5);
    EXPECT_EQ(porting::string("Zm9vYmE="), output);

    // BASE64("foobar")
    output = Base64Encoder::fromArray(buffer, 6);
    EXPECT_EQ(porting::string("Zm9vYmFy"), output);
}


TEST_F(PortableObjectsTest, base64ToBytesTest) {
    char buffer[] = { 'f', 'o', 'o', 'b', 'a', 'r' };
    porting::vector<char> output;

    // BASE64("")
    output = Base64Decoder::fromString("");
    EXPECT_EQ(0u, output.size());

    // BASE64("f")
    output = Base64Decoder::fromString("Zg==");
    EXPECT_EQ(1u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer+1), output);

    // BASE64("fo")
    output = Base64Decoder::fromString("Zm8=");
    EXPECT_EQ(2u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 2), output);

    // BASE64("foo")
    output = Base64Decoder::fromString("Zm9v");
    EXPECT_EQ(3u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 3), output);

    // BASE64("foob")
    output = Base64Decoder::fromString("Zm9vYg==");
    EXPECT_EQ(4u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 4), output);

    // BASE64("foob") - without padding
    output = Base64Decoder::fromString("Zm9vYg");
    EXPECT_EQ(4u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 4), output);

    // BASE64("fooba")
    output = Base64Decoder::fromString("Zm9vYmE=");
    EXPECT_EQ(5u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 5), output);

    // BASE64("fooba") - without padding
    output = Base64Decoder::fromString("Zm9vYmE");
    EXPECT_EQ(5u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 5), output);

    // BASE64("foobar")
    output = Base64Decoder::fromString("Zm9vYmFy");
    EXPECT_EQ(6u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 6), output);

    // BASE64("foobar") - extra padding
    output = Base64Decoder::fromString("Zm9vYmFy===");
    EXPECT_EQ(6u, output.size());
    EXPECT_EQ(porting::vector<char>(buffer, buffer + 6), output);

}

TEST_F(PortableObjectsTest, formatUUIDTest) {
    unsigned char buffer[] = { 0xA6, 0x81, 0x29, 0xD3, 0x57, 0x5B, 0x4F, 0x1A, 0x9C, 0xBA, 0x32, 0x23, 0x84, 0x6C, 0xF7, 0xC3 };
    porting::string output = formatUUID(buffer, sizeof(buffer));
    EXPECT_EQ(porting::string("a68129d3-575b-4f1a-9cba-3223846cf7c3"), output);
}

struct worker {
    virtual ~worker() {}
    virtual void operator() () {
        run();
    }
    virtual void run () = 0;
};

struct testClass {
    int m_value;
};

TEST_F(PortableObjectsTest, testFuturePromiseInt) {

    porting::promise<int> int_promise;
    porting::unique_future<int> int_future = int_promise.get_future();

    struct worker1: public worker {
        worker1(abr::porting::promise<int>& p) :m_p(p) {}
        void run () {
            m_p.set_value(22);
        }
        abr::porting::promise<int>& m_p;
    };
    EXPECT_EQ(future_state::waiting, int_future.get_state());
    EXPECT_FALSE(int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_FALSE(int_future.has_value());
    EXPECT_FALSE(int_future.is_ready());

    porting::auto_ptr<worker> w(new worker1(int_promise));
    porting::thread newThread(&worker::run, w.get());

    EXPECT_EQ(22,int_future.get());
    EXPECT_EQ(future_state::ready,int_future.get_state());
    EXPECT_TRUE(int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_TRUE(int_future.has_value());
    EXPECT_TRUE(int_future.is_ready());
}

TEST_F(PortableObjectsTest, testFuturePromiseVoid) {
    abr::porting::promise<void> void_promise;
    abr::porting::unique_future<void> void_future = void_promise.get_future();

    struct worker1: public worker {
        worker1(abr::porting::promise<void>& p) :m_p(p) {}
        void run () {
            m_p.set_value();
        }
        abr::porting::promise<void>& m_p;
    };


    EXPECT_EQ(future_state::waiting,void_future.get_state());
    EXPECT_FALSE(void_future.timed_wait(porting::milliseconds(100)));
    EXPECT_FALSE(void_future.has_value());
    EXPECT_FALSE(void_future.is_ready());

    porting::auto_ptr<worker> w(new worker1(void_promise));
    porting::thread newThread(&worker::run, w.get());

    void_future.get();
    EXPECT_EQ(future_state::ready,void_future.get_state());
    EXPECT_TRUE(void_future.timed_wait(porting::milliseconds(100)));
    EXPECT_TRUE(void_future.has_value());
    EXPECT_TRUE(void_future.is_ready());

}

// shared_future
TEST_F(PortableObjectsTest, testFuturePromiseSharedInt) {
    abr::porting::promise<int> int_promise;
    abr::porting::unique_future<int> int_future = int_promise.get_future();
    abr::porting::shared_future<int> shared_int_future = int_future.share();

    struct worker1: public worker {
        worker1(abr::porting::promise<int>& p) :m_p(p) {}
        void run () {
            m_p.set_value(22);
        }
        abr::porting::promise<int>& m_p;
    };

    EXPECT_EQ(future_state::waiting,shared_int_future.get_state());
    EXPECT_FALSE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_FALSE(shared_int_future.has_value());
    EXPECT_FALSE(shared_int_future.is_ready());

    porting::auto_ptr<worker> w(new worker1(int_promise));
    porting::thread newThread(&worker::run, w.get());

    EXPECT_EQ(22,shared_int_future.get());
    EXPECT_EQ(future_state::ready,shared_int_future.get_state());
    EXPECT_TRUE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_TRUE(shared_int_future.has_value());
    EXPECT_TRUE(shared_int_future.is_ready());
}

// shared_future reference
TEST_F(PortableObjectsTest, testFuturePromiseSharedIntRef) {
    abr::porting::promise<int&> int_promise;
    abr::porting::unique_future<int&> int_future = int_promise.get_future();
    abr::porting::shared_future<int&> shared_int_future = int_future.share();

    struct worker1: public worker {
        worker1(abr::porting::promise<int&>& p, int& v) :m_p(p), m_v(v) {}
        void run () {
            m_v = 22;
            m_p.set_value(m_v);
        }
        abr::porting::promise<int&>& m_p;
        int& m_v;
    };

    EXPECT_EQ(future_state::waiting,shared_int_future.get_state());
    EXPECT_FALSE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_FALSE(shared_int_future.has_value());
    EXPECT_FALSE(shared_int_future.is_ready());

    int testVal = porting::numeric_limits<int>::max();
    porting::auto_ptr<worker> w(new worker1(int_promise, testVal));
    porting::thread newThread(&worker::run, w.get());

    EXPECT_EQ(22,shared_int_future.get());
    EXPECT_EQ(future_state::ready,shared_int_future.get_state());
    EXPECT_TRUE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_TRUE(shared_int_future.has_value());
    EXPECT_TRUE(shared_int_future.is_ready());
}

// shared_future class

TEST_F(PortableObjectsTest, testFuturePromiseSharedClass) {
    abr::porting::promise<testClass> int_promise;
    abr::porting::unique_future<testClass> int_future = int_promise.get_future();
    abr::porting::shared_future<testClass> shared_int_future = int_future.share();

    struct worker1: public worker {
        worker1(abr::porting::promise<testClass>& p, testClass v) :m_p(p), m_v(v) {}
        void run () {
            m_v.m_value = 22;
            m_p.set_value(m_v);
        }
        abr::porting::promise<testClass>& m_p;
        testClass m_v;
    };

    EXPECT_EQ(future_state::waiting,shared_int_future.get_state());
    EXPECT_FALSE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_FALSE(shared_int_future.has_value());
    EXPECT_FALSE(shared_int_future.is_ready());

    testClass testVal;
    testVal.m_value = porting::numeric_limits<int>::max();
    porting::auto_ptr<worker> w(new worker1(int_promise, testVal));
    porting::thread newThread(&worker::run, w.get());

    EXPECT_EQ(22,shared_int_future.get().m_value);
    EXPECT_EQ(future_state::ready,shared_int_future.get_state());
    EXPECT_TRUE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_TRUE(shared_int_future.has_value());
    EXPECT_TRUE(shared_int_future.is_ready());
}

// shared_future class reference

TEST_F(PortableObjectsTest, testFuturePromiseSharedClassRef) {
    abr::porting::promise<testClass&> int_promise;
    abr::porting::unique_future<testClass&> int_future = int_promise.get_future();
    abr::porting::shared_future<testClass&> shared_int_future = int_future.share();

    struct worker1: public worker {
        worker1(abr::porting::promise<testClass&>& p, testClass& v) :m_p(p), m_v(v) {}
        void run () {
            m_v.m_value = 22;
            m_p.set_value(m_v);
        }
        abr::porting::promise<testClass&>& m_p;
        testClass& m_v;
    };

    EXPECT_EQ(future_state::waiting,shared_int_future.get_state());
    EXPECT_FALSE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_FALSE(shared_int_future.has_value());
    EXPECT_FALSE(shared_int_future.is_ready());

    testClass testVal;
    testVal.m_value = porting::numeric_limits<int>::max();
    porting::auto_ptr<worker> w(new worker1(int_promise, testVal));
    porting::thread newThread(&worker::run, w.get());

    EXPECT_EQ(22,shared_int_future.get().m_value);
    EXPECT_EQ(future_state::ready,shared_int_future.get_state());
    EXPECT_TRUE(shared_int_future.timed_wait(porting::milliseconds(100)));
    EXPECT_TRUE(shared_int_future.has_value());
    EXPECT_TRUE(shared_int_future.is_ready());
}


};//porting

};//abr

