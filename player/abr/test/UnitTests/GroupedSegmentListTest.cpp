#include "GroupedSegmentListTest.h"


#include <iostream>

namespace abr {


GroupedSegmentListTest::GroupedSegmentListTest() {
    EXPECT_EQ(m_gsl.begin(), m_gsl.end());
    EXPECT_TRUE(m_gsl.empty());
}

bool GroupedSegmentListTest::checkGopListSizeEquals(size_t size) {
    return m_gsl.m_gopList.size() == size;
}


TEST_F(GroupedSegmentListTest, testBeginEnd) {
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::NORMAL, true));

    EXPECT_FALSE(m_gsl.empty());
    EXPECT_NE(m_gsl.begin(), m_gsl.end());
    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.begin()->pcr);

    m_gsl.clear();

    EXPECT_TRUE(m_gsl.empty());
}

TEST_F(GroupedSegmentListTest, testRBeginREnd) {
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::NORMAL, true));

    EXPECT_NE(m_gsl.rbegin(), m_gsl.rend());
    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.rbegin()->pcr);
}

TEST_F(GroupedSegmentListTest, testEmptyFrontBackPushBackPopFront) {
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::NORMAL, true));

    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.back().pcr);
    EXPECT_FALSE(m_gsl.empty());

    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(200), abr::deliverer::unpaced::Segment::NORMAL, true));

    EXPECT_EQ(iso13818_1::PCR(200), m_gsl.back().pcr);

    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(300), abr::deliverer::unpaced::Segment::END_OF_CHUNK, false));

    EXPECT_EQ(iso13818_1::PCR(300), m_gsl.back().pcr);

    
    EXPECT_TRUE(checkGopListSizeEquals(2));
    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.front().pcr);
    EXPECT_EQ(iso13818_1::PCR(300), m_gsl.back().pcr);
    m_gsl.pop_front();
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(200), m_gsl.front().pcr);
    EXPECT_EQ(iso13818_1::PCR(300), m_gsl.back().pcr);
    m_gsl.pop_front();
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(300), m_gsl.front().pcr);
    EXPECT_EQ(iso13818_1::PCR(300), m_gsl.back().pcr);
    EXPECT_FALSE(m_gsl.empty());
    m_gsl.pop_front();
    EXPECT_TRUE(checkGopListSizeEquals(0));
    EXPECT_TRUE(m_gsl.empty());
}

TEST_F(GroupedSegmentListTest, testPushFront) {
    m_gsl.push_front(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.front().pcr);
    m_gsl.push_front(abr::deliverer::unpaced::Segment(iso13818_1::PCR(50), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(50), m_gsl.front().pcr);
}

TEST_F(GroupedSegmentListTest, testClear) {
    EXPECT_TRUE(checkGopListSizeEquals(0));
    m_gsl.clear();
    EXPECT_TRUE(checkGopListSizeEquals(0));
    m_gsl.push_front(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    m_gsl.clear();
    EXPECT_TRUE(checkGopListSizeEquals(0));
}

TEST_F(GroupedSegmentListTest, testInsert) {
    // Insert into empty gop list.
    GroupedSegmentList<abr::deliverer::unpaced::Segment>::iterator i = m_gsl.end();
    m_gsl.insert(i, abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.front().pcr);

    // Insert at the end of the gop list.
    i = m_gsl.end();
    m_gsl.insert(i, abr::deliverer::unpaced::Segment(iso13818_1::PCR(200), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.front().pcr);
    EXPECT_EQ(iso13818_1::PCR(200), m_gsl.back().pcr);
    EXPECT_EQ(static_cast<size_t>(2), m_gsl.frontGop().size());

    // Insert at the beginning of the gop list.
    i = m_gsl.begin();
    m_gsl.insert(i, abr::deliverer::unpaced::Segment(iso13818_1::PCR(50), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(50), m_gsl.front().pcr);
    EXPECT_EQ(static_cast<size_t>(3), m_gsl.frontGop().size());

    // Insert somewhere in the middle.
    i = m_gsl.begin();
    ++i;
    m_gsl.insert(i, abr::deliverer::unpaced::Segment(iso13818_1::PCR(75), abr::deliverer::unpaced::Segment::START_OF_CHUNK, false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(50), m_gsl.front().pcr);
    EXPECT_EQ(static_cast<size_t>(4), m_gsl.frontGop().size());

    porting::vector<porting::uint64_t> pcrs =
        porting::list_of<porting::uint64_t>(50)(75)(100)(200);

    porting::vector<porting::uint64_t>::const_iterator pi = pcrs.begin();
    for (i = m_gsl.begin(); i != m_gsl.end() && pi != pcrs.end(); ++pi, ++i) {
        EXPECT_EQ(*pi, i->pcr.getValue());
    }

    EXPECT_EQ(pi, pcrs.end());
    EXPECT_EQ(i, m_gsl.end());
}

TEST_F(GroupedSegmentListTest, testMoveAndAppend) {
    for (int count = 0; count < 16; ++count) {
        GroupedSegmentList<abr::deliverer::unpaced::Segment> gslEmpty;
        GroupedSegmentList<abr::deliverer::unpaced::Segment> gsl1;
        GroupedSegmentList<abr::deliverer::unpaced::Segment> gsl2;
        GroupedSegmentList<abr::deliverer::unpaced::Segment> gsl3;
        porting::vector<GroupedSegmentList<abr::deliverer::unpaced::Segment> *> gslArr =
            porting::list_of<GroupedSegmentList<abr::deliverer::unpaced::Segment> *>
                (&gslEmpty)(&gsl1)(&gsl2)(&gsl3);

        gsl1.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::START_OF_CHUNK, true));
        gsl1.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(200), abr::deliverer::unpaced::Segment::START_OF_CHUNK, true));
        gsl1.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(300), abr::deliverer::unpaced::Segment::START_OF_CHUNK, true));
        gsl2.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(400), abr::deliverer::unpaced::Segment::START_OF_CHUNK, true));
        gsl2.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(500), abr::deliverer::unpaced::Segment::START_OF_CHUNK, true));
        gsl3.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(600), abr::deliverer::unpaced::Segment::START_OF_CHUNK, true));
        
        GroupedSegmentList<abr::deliverer::unpaced::Segment> *gslPtrs[2] = { gslArr[count / 4], gslArr[count % 4] };

        porting::vector<porting::uint64_t> expect;

        for (GroupedSegmentList<abr::deliverer::unpaced::Segment> **gslPtr = gslPtrs; gslPtr < gslPtrs + 2; ++gslPtr) {
            if (gslPtr == gslPtrs || gslPtrs[0] != gslPtrs[1]) {
                if (*gslPtr == &gsl1) {
                    expect.push_back(100);
                    expect.push_back(200);
                    expect.push_back(300);
                } else if (*gslPtr == &gsl2) {
                    expect.push_back(400);
                    expect.push_back(500);
                } else if (*gslPtr == &gsl3) {
                    expect.push_back(600);
                } else if (*gslPtr != &gslEmpty) {
                    FAIL() << "Error in test" ; // Error in test.
                }
            }
        }

        gslPtrs[0]->moveAndAppend(*gslPtrs[1]);

        if (gslPtrs[0] != gslPtrs[1]) {
            EXPECT_TRUE(gslPtrs[1]->empty());
        }

        GroupedSegmentList<abr::deliverer::unpaced::Segment>::iterator i = gslPtrs[0]->begin(); 
        porting::vector<porting::uint64_t>::iterator e = expect.begin();
        for (; i != gslPtrs[0]->end() && e != expect.end(); ++i, ++e) {
            EXPECT_EQ(*e, i->pcr.getValue());            
        }
        EXPECT_EQ(gslPtrs[0]->end(), i);
        EXPECT_EQ(expect.end(), e);
    }
}

TEST_F(GroupedSegmentListTest, testDiscardGop) {
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::NORMAL, true));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(200), abr::deliverer::unpaced::Segment::NORMAL, true));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(300), abr::deliverer::unpaced::Segment::NORMAL, false));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(400), abr::deliverer::unpaced::Segment::NORMAL, true));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(500), abr::deliverer::unpaced::Segment::END_OF_CHUNK, false));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(600), abr::deliverer::unpaced::Segment::NORMAL, true));

    EXPECT_TRUE(checkGopListSizeEquals(4));

    EXPECT_EQ(iso13818_1::PCR(100), m_gsl.front().pcr);
    EXPECT_TRUE(m_gsl.discardGop(true));
    EXPECT_TRUE(checkGopListSizeEquals(3));
    EXPECT_EQ(iso13818_1::PCR(200), m_gsl.front().pcr);
    EXPECT_TRUE(m_gsl.discardGop(true));
    EXPECT_TRUE(checkGopListSizeEquals(2));
    EXPECT_EQ(iso13818_1::PCR(400), m_gsl.front().pcr);
    EXPECT_TRUE(m_gsl.discardGop(true));
    EXPECT_TRUE(checkGopListSizeEquals(2));
    EXPECT_EQ(iso13818_1::PCR(500), m_gsl.front().pcr);
    EXPECT_FALSE(m_gsl.discardGop(true));
    EXPECT_TRUE(checkGopListSizeEquals(2));
    EXPECT_EQ(iso13818_1::PCR(500), m_gsl.front().pcr);
    EXPECT_TRUE(m_gsl.discardGop(false));
    EXPECT_TRUE(checkGopListSizeEquals(1));
    EXPECT_EQ(iso13818_1::PCR(600), m_gsl.front().pcr);
    EXPECT_TRUE(m_gsl.discardGop(true));
    EXPECT_TRUE(checkGopListSizeEquals(0));
    EXPECT_TRUE(m_gsl.empty());
    EXPECT_FALSE(m_gsl.discardGop(true));
}

TEST_F(GroupedSegmentListTest, testDiscardExpiredContent) {
    GroupedSegmentList<abr::deliverer::unpaced::TsSegment> gslTS;

    gslTS.push_back(
        abr::deliverer::unpaced::TsSegment(
            0, 0, abr::deliverer::unpaced::TsSegment::Timestamp(true, iso13818_1::PCR(100)), true, false, abr::deliverer::unpaced::Segment::NORMAL
            )
        );
    gslTS.push_back(
        abr::deliverer::unpaced::TsSegment(
            0, 0, abr::deliverer::unpaced::TsSegment::Timestamp(true, iso13818_1::PCR(200)), true, false, abr::deliverer::unpaced::Segment::NORMAL
            )
        );
    gslTS.push_back(
        abr::deliverer::unpaced::TsSegment(
            0, 0, abr::deliverer::unpaced::TsSegment::Timestamp(true, iso13818_1::PCR(300)), false, false, abr::deliverer::unpaced::Segment::NORMAL
            )
        );
    gslTS.push_back(
        abr::deliverer::unpaced::TsSegment(
            0, 0, abr::deliverer::unpaced::TsSegment::Timestamp(true, iso13818_1::PCR(400)), true, false, abr::deliverer::unpaced::Segment::NORMAL
            )
        );
    gslTS.push_back(
        abr::deliverer::unpaced::TsSegment(
            0, 0, abr::deliverer::unpaced::TsSegment::Timestamp(true, iso13818_1::PCR(500)), false, false, abr::deliverer::unpaced::Segment::END_OF_CHUNK
            )
        );
    gslTS.push_back(
        abr::deliverer::unpaced::TsSegment(
            0, 0, abr::deliverer::unpaced::TsSegment::Timestamp(true, iso13818_1::PCR(600)), true, false, abr::deliverer::unpaced::Segment::NORMAL
            )
        );

    EXPECT_FALSE(gslTS.discardExpiredContent(iso13818_1::PCR(50)));
    EXPECT_EQ(iso13818_1::PCR(100), gslTS.front().pcr);
    EXPECT_TRUE(gslTS.discardExpiredContent(iso13818_1::PCR(101)));
    EXPECT_EQ(iso13818_1::PCR(200), gslTS.front().pcr);
    EXPECT_FALSE(gslTS.discardExpiredContent(iso13818_1::PCR(300)));
    EXPECT_EQ(iso13818_1::PCR(200), gslTS.front().pcr);
    EXPECT_TRUE(gslTS.discardExpiredContent(iso13818_1::PCR(301)));
    EXPECT_EQ(iso13818_1::PCR(400), gslTS.front().pcr);
}

TEST_F(GroupedSegmentListTest, testIterate) {
    // Create test list
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(100), abr::deliverer::unpaced::Segment::NORMAL, true));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(200), abr::deliverer::unpaced::Segment::NORMAL, true));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(300), abr::deliverer::unpaced::Segment::NORMAL, false));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(400), abr::deliverer::unpaced::Segment::NORMAL, true));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(500), abr::deliverer::unpaced::Segment::END_OF_CHUNK, false));
    m_gsl.push_back(abr::deliverer::unpaced::Segment(iso13818_1::PCR(600), abr::deliverer::unpaced::Segment::NORMAL, true));

    // Sanity check that there are 4 GOPs in the list
    EXPECT_TRUE(checkGopListSizeEquals(4));

    // Expected data
    const iso13818_1::PCR::PCR_BASE_TYPE expected_pcr[] = {100u, 200u, 300u, 400u, 500u, 600u};
    const size_t num_segments = sizeof(expected_pcr)/ sizeof(expected_pcr[0]);

    // Forwards
    GroupedSegmentList<abr::deliverer::unpaced::Segment>::iterator segmentIter = m_gsl.begin();
    for (int ii = 0; ii < static_cast<int>(num_segments); ++ii)
    {
        // Check iterator is not at end
        EXPECT_NE(m_gsl.end(), segmentIter);

        // Check the iterator points to the expected data
        EXPECT_EQ(expected_pcr[ii], segmentIter->pcr.getValue());

        // Advance the iterator
        ++segmentIter;
    }
    // Check iterator is at end
    EXPECT_EQ(m_gsl.end(), segmentIter);

    // Rewinding the original iterator from it's terminus
    for (int ii = static_cast<int>(num_segments) - 1; ii >= 0; --ii) {
        // Rewind the iterator
        --segmentIter;

        // Check iterator is not at end
        EXPECT_NE(m_gsl.end(), segmentIter);

        // Check the iterator points to the expected data
        EXPECT_EQ(expected_pcr[ii], segmentIter->pcr.getValue());
    }
    // Check iterator is at end
    EXPECT_EQ(m_gsl.begin(), segmentIter);

    // Rewinding the end() iterator
    segmentIter = m_gsl.end();
    for (int ii = static_cast<int>(num_segments) - 1; ii >= 0; --ii) {
        // Rewind the iterator
        --segmentIter;

        // Check iterator is not at end
        EXPECT_NE(m_gsl.end(), segmentIter);

        // Check the iterator points to the expected data
        EXPECT_EQ(expected_pcr[ii], segmentIter->pcr.getValue());
    }
    // Check iterator is at end
    EXPECT_EQ(m_gsl.begin(), segmentIter);

    // Backwards
    GroupedSegmentList<abr::deliverer::unpaced::Segment>::reverse_iterator backSegmentIter = m_gsl.rbegin();
    for (int ii = static_cast<int>(num_segments) - 1; ii >= 0; --ii)
    {
        // Check iterator is not at end
        EXPECT_NE(m_gsl.rend(), backSegmentIter);

        // Check the iterator points to the expected data
        EXPECT_EQ(expected_pcr[ii], backSegmentIter->pcr.getValue());

        // Advance the iterator
        ++backSegmentIter;
    }
    // Check iterator is at end
    EXPECT_EQ(m_gsl.rend(), backSegmentIter);

}

}

