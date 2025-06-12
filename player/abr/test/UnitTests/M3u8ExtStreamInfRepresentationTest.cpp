/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "M3u8ExtStreamInfRepresentationTest.h"

namespace abr {
namespace m3u8 {

porting::string M3u8ExtStreamInfRepresentationTest::getAudioCodec(porting::auto_ptr<M3u8ExtStreamInfRepresentation>& rep) {
    return rep->m_audioCodec;
}
porting::string M3u8ExtStreamInfRepresentationTest::getVideoCodec(porting::auto_ptr<M3u8ExtStreamInfRepresentation>& rep) {
    return rep->m_videoCodec;
}

// Pass an empty vector of codecs. Nothing happens.
TEST_F(M3u8ExtStreamInfRepresentationTest, parseCodecsStringTest_emptyCodecs) {
    M3u8Tag::TagMapType map;
    const porting::shared_ptr<ByteRangeUri> uriDetails;
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    porting::auto_ptr<M3u8ExtStreamInfRepresentation> rep(new M3u8ExtStreamInfRepresentation(uriDetails, 0, 0, 0, 0, "", map, mediaSources, 0));
    rep->parseCodecsString("");

    EXPECT_EQ("", getVideoCodec(rep));
    EXPECT_EQ("", getAudioCodec(rep));
}

// Pass two unrecognised codecs. First one is assigned to video, second to audio.
TEST_F(M3u8ExtStreamInfRepresentationTest, parseCodecsStringTest_codecNotFound) {
    M3u8Tag::TagMapType map;
    const porting::shared_ptr<ByteRangeUri> uriDetails;
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    porting::auto_ptr<M3u8ExtStreamInfRepresentation> rep(new M3u8ExtStreamInfRepresentation(uriDetails, 0, 0, 0, 0, "", map, mediaSources, 0));
    rep->parseCodecsString("blah1 , blah2"); // Let's also check that empty spaces have been removed OK

    EXPECT_EQ("blah1", getVideoCodec(rep));
    EXPECT_EQ("blah2", getAudioCodec(rep));
}

// A good codec for audio and an unrecognised codec for video.
TEST_F(M3u8ExtStreamInfRepresentationTest, parseCodecsStringTest_audioFoundVideoNotFound) {
    M3u8Tag::TagMapType map;
    const porting::shared_ptr<ByteRangeUri> uriDetails;
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    porting::auto_ptr<M3u8ExtStreamInfRepresentation> rep(new M3u8ExtStreamInfRepresentation(uriDetails, 0, 0, 0, 0, "", map, mediaSources, 0));
    rep->parseCodecsString("blah,mp4a.");

    EXPECT_EQ("blah", getVideoCodec(rep));
    EXPECT_EQ("mp4a.", getAudioCodec(rep));
}

// A good codec for video and an unrecognised codec for audio.
TEST_F(M3u8ExtStreamInfRepresentationTest, parseCodecsStringTest_audioNotFoundVideoFound) {
    M3u8Tag::TagMapType map;
    const porting::shared_ptr<ByteRangeUri> uriDetails;
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    porting::auto_ptr<M3u8ExtStreamInfRepresentation> rep(new M3u8ExtStreamInfRepresentation(uriDetails, 0, 0, 0, 0, "", map, mediaSources, 0));
    rep->parseCodecsString("avc1.,blah");

    EXPECT_EQ("avc1.", getVideoCodec(rep));
    EXPECT_EQ("blah", getAudioCodec(rep));
}

// Pass recognised codecs for both video and audio.
TEST_F(M3u8ExtStreamInfRepresentationTest, parseCodecsStringTest_audioFoundVideoFound) {
    M3u8Tag::TagMapType map;
    const porting::shared_ptr<ByteRangeUri> uriDetails;
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    porting::auto_ptr<M3u8ExtStreamInfRepresentation> rep(new M3u8ExtStreamInfRepresentation(uriDetails, 0, 0, 0, 0, "", map, mediaSources, 0));
    rep->parseCodecsString("avc1.,mp4a.");

    EXPECT_EQ("avc1.", getVideoCodec(rep));
    EXPECT_EQ("mp4a.", getAudioCodec(rep));
}

} // abr
} // m3u8
