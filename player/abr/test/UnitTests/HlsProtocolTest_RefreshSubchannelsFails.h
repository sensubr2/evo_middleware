#ifndef HLSPROTOCOLTEST_REFRESHSUBCHANNELSFAILS_H
#define HLSPROTOCOLTEST_REFRESHSUBCHANNELSFAILS_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "gtest/gtest.h"
#include "HlsProtocol.h"
#include "M3u8FileParser.h"
#include "AsyncCallbackHelper.h"

namespace abr {

// warning, gtest - test case names and test names should not contain underscores
// https://code.google.com/p/googletest/wiki/FAQ#Why_should_not_test_case_names_and_test_names_contain_underscore

class HlsProtocolTest_RefreshSubchannelsFails
    : public ::testing::Test
    , public NullFragmentRequester
    , public NullAsyncBridge
    , public NullDocumentRequester
    , public NullEventQueue
    , public NullDeliveryQueue
    , public NullChunkSegmenterProvider
    , public NullBaseBandwidthPolicy
{
public:
    HlsProtocolTest_RefreshSubchannelsFails();
    virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs);
    virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams);
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus);
    virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() { return &m_deliveryPosition; }

protected:
    ConfigStruct m_config;
    porting::vector<ABR_SUBCHANNEL_DETAIL> m_refreshSubchannelsResult;
    porting::vector<porting::string> m_refreshSubchannelsResultNames;
    DurationMs m_refreshSubchannelsResultBlockDuration;
    DeliveryPositionStorage m_deliveryPosition;

    porting::vector<porting::pair<abr_uint16_t, ABR_STREAM_TYPE> > m_refreshStreamsResult;
};

} // namespace abr

#endif

#endif
