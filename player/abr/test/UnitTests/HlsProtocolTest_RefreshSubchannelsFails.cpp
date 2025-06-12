/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "HlsProtocolTest_RefreshSubchannelsFails.h"

namespace abr {

HlsProtocolTest_RefreshSubchannelsFails::HlsProtocolTest_RefreshSubchannelsFails() : m_refreshSubchannelsResultBlockDuration(0) {}

void HlsProtocolTest_RefreshSubchannelsFails::refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {
    m_refreshSubchannelsResult.clear();

    for (int i = 0; i < subchanCollectionSize; i++) {
        subchanCollection[i]._canBeSelected = 0; // unselect all subchannels

        m_refreshSubchannelsResult.push_back(subchanCollection[i]);
        if (subchanCollection[i]._name != NULL) {
            m_refreshSubchannelsResultNames.push_back(subchanCollection[i]._name);
        }
    }

    m_refreshSubchannelsResultBlockDuration = chunkDurationMs;
}

void HlsProtocolTest_RefreshSubchannelsFails::refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    m_refreshStreamsResult.clear();

    porting::pair<abr_uint16_t, ABR_STREAM_TYPE> p;
    for (int i = 0; i < noOfStreams; i++) {
        p = porting::make_pair(streams[i]._id, streams[i]._type);
        m_refreshStreamsResult.push_back(p);
    }
}

RETRIEVAL_ERROR_ACTION HlsProtocolTest_RefreshSubchannelsFails::handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION result = ABR_RETRY;
    if(abrStatus == ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION) {
        result = ABR_DONT_RETRY;
    }
    return result;
}

static porting::vector<char> fromString(const porting::string& str) {
    return porting::vector<char>(str.begin(), str.end());
}

TEST_F(HlsProtocolTest_RefreshSubchannelsFails, oneSubchannelTwoStreams) {
    const porting::string s = "#EXTM3U\n"
                              "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
                              "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
                              "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
                              "variant.m3u8\n";

    porting::vector<char> document = fromString(s);

    HlsProtocol protocol(NULL, m_config, *this, *this, *this, "http://unittest/master.m3u8", "http://unittest/master.m3u8", document, *this, *this, *this, *this, "");

    EXPECT_EQ(TuneStage1Complete, protocol.beginTune(getCurrentTime()));
    EXPECT_EQ(TuneFailed, protocol.completeTune(getCurrentTime()));

    // Check what we were passed in refreshSubchannels callback
    EXPECT_EQ(1u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(3000u, m_refreshSubchannelsResult[0]._bitrate);

    EXPECT_EQ(0u, m_refreshSubchannelsResultNames.size());
    EXPECT_EQ(1280, m_refreshSubchannelsResult[0]._horizontalRes);
    EXPECT_EQ(720, m_refreshSubchannelsResult[0]._verticalRes);
    EXPECT_EQ(0, m_refreshSubchannelsResult[0]._canBeSelected);
    EXPECT_EQ(2000, m_refreshSubchannelsResultBlockDuration);

    // Check what we were passed in refreshStreams callback
    EXPECT_EQ(0u, m_refreshStreamsResult.size()); // As tune failed on refreshSubchannels, refreshStreams callback will not be made.
}

} // namespace abr

#endif
