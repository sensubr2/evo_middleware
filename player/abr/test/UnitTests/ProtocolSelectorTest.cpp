/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "gtest/gtest.h"

#include "ProtocolSelector.h"
#include "Protocol.h"

#include "AsyncCallbackHelper.h"

namespace abr {

class ProtocolSelectorTest
    : public ::testing::Test
    , public NullAsyncDownloadClient
    , public NullAsyncBridge
    , public NullFragmentRequester
    , public NullDocumentRequester
    , public NullEventQueue
    , public NullDeliveryQueue
    , public NullChunkSegmenterProvider
    , public NullBaseBandwidthPolicy
{
public:
    ProtocolSelectorTest();
    ~ProtocolSelectorTest();
protected:
    ConfigStruct m_config;
    porting::auto_ptr<ProtocolSelector> m_selector;

    static porting::vector<char> fromString(const porting::string& str) {
        return porting::vector<char>(str.begin(), str.end());
    }

};

ProtocolSelectorTest::ProtocolSelectorTest() {
    m_selector.reset(new ProtocolSelector(NULL, m_config, *this, *this, *this, *this, *this, *this, *this));
}
ProtocolSelectorTest::~ProtocolSelectorTest() {
}

TEST_F(ProtocolSelectorTest, DocumentEmpty) {
    porting::vector<char> doc;

    porting::shared_ptr<Protocol> protocol( m_selector->documentTransferComplete("http://test.example.com/master.m3u8", doc, ""));

    EXPECT_EQ(static_cast<Protocol*>(NULL), protocol.get());
}

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
TEST_F(ProtocolSelectorTest, DocumentM3U8) {
    const porting::string s = "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
        "1000.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
        "2000.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "3000.m3u8\n";

    porting::vector<char> doc = fromString(s);

    porting::shared_ptr<Protocol> protocol( m_selector->documentTransferComplete("http://test.example.com/master.m3u8", doc, "") );

    EXPECT_NE(static_cast<Protocol*>(NULL), protocol.get());
    // should be a HlsProtocol object, but no good way to detect that?
}
#endif

TEST_F(ProtocolSelectorTest, DocumentPtr) {
    const porting::string s =
        "1.1\r\n"
        "Streamshaper/4876/0.0.0.0\r\n"
        "VOD\r\n"
        "10-100 5000 10\r\n"
        "0\r\n"
        "Thu, 12 May 2011 10:41:46 GMT 180209880000 6674440\r\n"
        "\r\n"
        "1000 1000 640 480\r\n"
        "1500 1500 1024 768\r\n"
        "2000 2000 1280 1024\r\n";

    porting::vector<char> doc = fromString(s);

    porting::shared_ptr<Protocol> protocol( m_selector->documentTransferComplete("http://test.example.com/master.m3u8", doc, "") );

    EXPECT_EQ(static_cast<Protocol*>(NULL), protocol.get());
}

}
