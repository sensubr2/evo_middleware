#include "LabelStreamTest.h"

namespace abr {
    // Accepted formats from LabelStream.cpp:
    // format = "Bitrate/${Name}"
    // format = "Media/subs/${language}/${streamId}"
    // format = "Media/audio/${language}/${streamId}/${mediaRate}/${codec}"
    // format = "Media/video/uknown/${streamId}/${mediaRate}"
    // format = "Media/other/uknown/${streamId}"

    TEST_F(LabelStreamTest, testLabelGeneration){

        LabelledStream label = "Bitrate/1000000";
        EXPECT_EQ(label, Label::fromBitrate(1000000));
        EXPECT_EQ(label, Label::fromBitrate("1000000"));

        label = "Media/video/unknown/5/1000000";
        EXPECT_EQ(label, Label::fromVideo(5, 1000000));
        LabelledStream outputLabel = "Media/video/unknown/5/500";
        EXPECT_EQ(outputLabel, Label::addMediaRate(label, 500));

        label = "Media/video/unknown/5/0";
        EXPECT_EQ(label, Label::fromVideo(5));
        EXPECT_EQ(outputLabel, Label::addMediaRate(label, 500));

        label = "Media/audio/eng/1/192000/0/ec-3";
        EXPECT_EQ(label, Label::fromAudio("eng", 1, "ec-3", 192000));
        EXPECT_EQ(label, Label::addMediaRate(label, 500));

        label = "Media/subs/eng/2/0/2048/stpp";
        EXPECT_EQ(label, Label::fromSubtitle("eng", 2, "stpp", 0, 2048));
        EXPECT_EQ(label, Label::addMediaRate(label, 500));

        label = "Media/other/unknown/99";
        EXPECT_EQ(label, Label::fromUnknownType(99));
        EXPECT_EQ(label, Label::addMediaRate(label, 500));

    }


    TEST_F(LabelStreamTest, testLabelParsing) {

        LabelledStream label = "Bitrate/1000000";
        EXPECT_TRUE(Label::hasBitrate(label));
        EXPECT_FALSE(Label::hasMedia(label));
        EXPECT_FALSE(Label::hasAudio(label));
        EXPECT_FALSE(Label::hasSubtitles(label));
        EXPECT_EQ(1000000, Label::getBitrate(label));

        label = "Media/subs/eng/2";
        EXPECT_FALSE(Label::hasBitrate(label));
        EXPECT_TRUE(Label::hasMedia(label));
        EXPECT_FALSE(Label::hasAudio(label));
        EXPECT_TRUE(Label::hasSubtitles(label));
        EXPECT_EQ(0, Label::getBitrate(label));
        EXPECT_EQ("eng", Label::getLanguage(label));
        EXPECT_EQ(2, Label::getStreamId(label));

        label = "Media/audio/eng/1/192/15/ec-3";
        EXPECT_FALSE(Label::hasBitrate(label));
        EXPECT_TRUE(Label::hasMedia(label));
        EXPECT_TRUE(Label::hasAudio(label));
        EXPECT_FALSE(Label::hasSubtitles(label));
        EXPECT_EQ(192, Label::getBitrate(label));
        EXPECT_EQ("eng", Label::getLanguage(label));
        EXPECT_EQ(1, Label::getStreamId(label));
        EXPECT_EQ("ec-3", Label::getCodec(label));
        // Lower 3 bits are masked off since they are not taken
        // from information in the MPD but rather are added internally
        // so we don't want to use them for matching adaptation sets
        EXPECT_EQ(8U, Label::getFlags(label));

        label = "Media/video/unknown/5/100000";
        EXPECT_FALSE(Label::hasBitrate(label));
        EXPECT_TRUE(Label::hasMedia(label));
        EXPECT_FALSE(Label::hasAudio(label));
        EXPECT_FALSE(Label::hasSubtitles(label));
        EXPECT_EQ(100000, Label::getBitrate(label));
        EXPECT_EQ("unknown", Label::getLanguage(label));
        EXPECT_EQ(5, Label::getStreamId(label));
        EXPECT_EQ("", Label::getCodec(label));

        label = "Media/other/unknown/99";
        EXPECT_FALSE(Label::hasBitrate(label));
        EXPECT_TRUE(Label::hasMedia(label));
        EXPECT_FALSE(Label::hasAudio(label));
        EXPECT_FALSE(Label::hasSubtitles(label));
        EXPECT_EQ(0, Label::getBitrate(label));
        EXPECT_EQ("unknown", Label::getLanguage(label));
        EXPECT_EQ(99, Label::getStreamId(label));
        EXPECT_EQ("", Label::getCodec(label));

    }

} // abr
