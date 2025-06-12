/*
 * Copyright (c) Synamedia. All rights reserved
 */

//#include "SegmentCountTest.h"
//#include "TSSegmentParser.h"
//#include "IsoBmffSegmentParser.h"
//#include "AsyncCallbackHelper.h"
//#include <fstream>
#include "AdtsFinderTest.h"

namespace abr {
namespace demux {

void AdtsFinderTest::generatePts(porting::auto_ptr<AdtsFinder>& adtsFinder, const iso13818_1::PCR &firstPTS, const iso13818_1::PCR *pts, abr::porting::vector<iso13818_1::PES *> &frames) {
    adtsFinder->generatePts(firstPTS, pts, frames);
}

unsigned int AdtsFinderTest::getSize(porting::auto_ptr<AdtsFinder>& adtsFinder) {
    return adtsFinder->size();
}

void AdtsFinderTest::onCompletedPes(porting::auto_ptr<AdtsFinder>& adtsFinder, const iso13818_1::PCR *pts) {
    adtsFinder->onCompletedPes(pts);
}


// Pass empty vector of frames to generatePts()
TEST_F(AdtsFinderTest, emptyVector) {
    porting::auto_ptr<AdtsFinder> adtsFinder(new AdtsFinder());
    const iso13818_1::PCR firstPTS(0);
    const iso13818_1::PCR endPts(90000);
    abr::porting::vector<iso13818_1::PES *> frames;

    generatePts(adtsFinder, firstPTS, &endPts, frames);

    EXPECT_EQ(0u, getSize(adtsFinder)); // We passed an empty array. Nothing happened.
}


// Pass valid data to generatePts()
TEST_F(AdtsFinderTest, validData) {
    porting::auto_ptr<AdtsFinder> adtsFinder(new AdtsFinder());
    const iso13818_1::PCR firstPTS(0);
    const iso13818_1::PCR endPts(90000);
    abr::porting::vector<iso13818_1::PES *> frames;
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());

    generatePts(adtsFinder, firstPTS, &endPts, frames);

    EXPECT_FALSE(frames.at(0)->m_pts.isValid()); // Hasn't been changed

    iso13818_1::PCR pcr1(30000);
    EXPECT_EQ(pcr1, frames.at(1)->m_pts);

    iso13818_1::PCR pcr2(60000);
    EXPECT_EQ(pcr2, frames.at(2)->m_pts);

    EXPECT_EQ(1u, getSize(adtsFinder)); // We ignored first one, reset AceessUnitFifo with the second one and only added third one
}


// End PTS is not specified.
TEST_F(AdtsFinderTest, noEndPts) {
    porting::auto_ptr<AdtsFinder> adtsFinder(new AdtsFinder());
    const iso13818_1::PCR firstPTS(90000);
    abr::porting::vector<iso13818_1::PES *> frames;
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());

    generatePts(adtsFinder, firstPTS, NULL, frames);
    EXPECT_FALSE(frames.at(0)->m_pts.isValid()); // Hasn't been changed
    EXPECT_EQ(firstPTS, frames.at(1)->m_pts); // As there is no end PTS, we use first PTS value + adjustment, which is 0 in this case
    EXPECT_EQ(firstPTS, frames.at(2)->m_pts); // As there is no end PTS, we use first PTS value + adjustment, which is 0 in this case
    EXPECT_EQ(1u, getSize(adtsFinder)); // We ignored first one, reset AceessUnitFifo with the second one and only added third one

    // Now call generatePts again. This time we will take a different code path, as m_lastFrameCountPerPes == frameCount
    abr::porting::vector<iso13818_1::PES *> frames2; // We crash in AdtsFinder destructor if I reuse the same vector again, so creating a new one.
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());
    generatePts(adtsFinder, firstPTS, NULL, frames2);
    EXPECT_FALSE(frames.at(0)->m_pts.isValid());
    EXPECT_EQ(firstPTS, frames.at(1)->m_pts);
    EXPECT_EQ(firstPTS, frames.at(2)->m_pts);
    EXPECT_EQ(3u, getSize(adtsFinder)); // Added more frames
}


// Call generatePts twice. Reuse data from the first call in the second call.
TEST_F(AdtsFinderTest, reuseData) {
    porting::auto_ptr<AdtsFinder> adtsFinder(new AdtsFinder());
    const iso13818_1::PCR firstPTS(0);
    const iso13818_1::PCR endPts(180000);
    abr::porting::vector<iso13818_1::PES *> frames;
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());

    generatePts(adtsFinder, firstPTS, &endPts, frames);

    EXPECT_FALSE(frames.at(0)->m_pts.isValid()); // Hasn't been changed

    iso13818_1::PCR pcr1(60000);
    EXPECT_EQ(pcr1, frames.at(1)->m_pts);

    iso13818_1::PCR pcr2(120000);
    EXPECT_EQ(pcr2, frames.at(2)->m_pts);

    EXPECT_EQ(1u, getSize(adtsFinder)); // We ignored first one, reset AceessUnitFifo with the second one and only added third one

    // second call - with NULL for end PTS. Will reuse old values
    abr::porting::vector<iso13818_1::PES *> frames2; // We crash in AdtsFinder destructor if I reuse the same vector again, so creating a new one.
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());

    generatePts(adtsFinder, firstPTS, 0, frames2);

    EXPECT_FALSE(frames2.at(0)->m_pts.isValid()); // Hasn't been changed

    EXPECT_EQ(pcr1, frames2.at(1)->m_pts);

    EXPECT_EQ(pcr2, frames2.at(2)->m_pts);

    iso13818_1::PCR pcr3(180000);
    EXPECT_EQ(pcr3, frames2.at(3)->m_pts);

    EXPECT_EQ(4u, getSize(adtsFinder)); // We added 3 more frames

    const iso13818_1::PCR pts(0);
    onCompletedPes(adtsFinder, &pts);
}

// Check some other code paths
TEST_F(AdtsFinderTest, MiscellaneousTests) {
    porting::auto_ptr<AdtsFinder> adtsFinder(new AdtsFinder());

    // m_lastDeltaBetweenPts == delta && m_lastFrameCountPerPes == frameCount
    const iso13818_1::PCR firstPTS(180000);
    const iso13818_1::PCR endPts(180000);
    abr::porting::vector<iso13818_1::PES *> frames;
    frames.push_back(new iso13818_1::PES());
    generatePts(adtsFinder, firstPTS, &endPts, frames);
    EXPECT_FALSE(frames.at(0)->m_pts.isValid()); // Hasn't been changed
    EXPECT_EQ(0u, getSize(adtsFinder));

    // m_lastDeltaBetweenPts == delta && m_lastFrameCountPerPes != frameCount
    frames.push_back(new iso13818_1::PES());
    frames.push_back(new iso13818_1::PES());
    generatePts(adtsFinder, firstPTS, &endPts, frames);
    EXPECT_FALSE(frames.at(0)->m_pts.isValid()); // Hasn't been changed
    EXPECT_EQ(endPts, frames.at(1)->m_pts);
    EXPECT_EQ(endPts, frames.at(2)->m_pts);
    EXPECT_EQ(1u, getSize(adtsFinder));

    // m_lastDeltaBetweenPts != delta && m_lastFrameCountPerPes == frameCount
    const iso13818_1::PCR firstPTS2(90000);
    abr::porting::vector<iso13818_1::PES *> frames2;
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());
    frames2.push_back(new iso13818_1::PES());
    generatePts(adtsFinder, firstPTS2, &endPts, frames2);
    EXPECT_FALSE(frames2.at(0)->m_pts.isValid()); // Hasn't been changed
    iso13818_1::PCR pcr1(120000);
    EXPECT_EQ(pcr1, frames2.at(1)->m_pts);
    iso13818_1::PCR pcr2(150000);
    EXPECT_EQ(pcr2, frames2.at(2)->m_pts);
    EXPECT_EQ(3u, getSize(adtsFinder));

    // m_lastDeltaBetweenPts != delta && m_lastFrameCountPerPes != frameCount is covered by validData test
}

} // demux
} // abr
