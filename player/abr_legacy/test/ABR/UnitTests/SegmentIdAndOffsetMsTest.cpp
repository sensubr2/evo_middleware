/*
 * Copyright (c) 2011: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "SegmentIdAndOffsetMsTest.h"

#include "SegmentIdAndOffsetMs.h"

namespace abr {

TEST_F(SegmentIdAndOffsetMsTest, testConstructZero) {
    SegmentIdAndOffsetMs v(5000);
    EXPECT_EQ(0U, v.m_segmentId);
    EXPECT_EQ(static_cast<long>(0), v.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testConstructDistance) {
    for (unsigned int count = 0; count < 20000; ++count) {
        SCOPED_TRACE(testing::Message() << "testConstructDistance : count = " << count);
        SegmentIdAndOffsetMs v(count, 5000);
        EXPECT_EQ(count / 5000, v.m_segmentId);
        EXPECT_EQ(static_cast<int>(count % 5000), v.m_offsetMs);
    }
}

TEST_F(SegmentIdAndOffsetMsTest, testConstructSegmentAndDistance) {
    for (int segmentCount = 1; segmentCount < 3; ++segmentCount) {
        for (int offsetCount = -5000; offsetCount < 5000; ++offsetCount) {
            SCOPED_TRACE(testing::Message() << "testConstructSegmentAndDistance : segmentCount = " << segmentCount
                << " offsetCount = " << offsetCount);
            SegmentIdAndOffsetMs v(segmentCount, offsetCount, 2000);
            
            int targetSegment = segmentCount + (offsetCount / 2000);
            if (offsetCount < 0 && offsetCount % 2000) {
                --targetSegment;
            }

            // Values below 0 are undefined.
            if (targetSegment >= 0) {
                int targetOffset = offsetCount % 2000;
                if (targetOffset < 0) {
                    targetOffset += 2000;
                }

                EXPECT_EQ(static_cast<unsigned int>(targetSegment), v.m_segmentId);
                EXPECT_EQ(targetOffset, v.m_offsetMs);
            }
        }
    }
}

TEST_F(SegmentIdAndOffsetMsTest, testCopyConstruct) {
    SegmentIdAndOffsetMs v1(5, 100, 5000);
    SegmentIdAndOffsetMs v2(v1);

    EXPECT_EQ(v2.m_segmentId, v1.m_segmentId);
    EXPECT_EQ(v2.m_offsetMs, v1.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testToMilliseconds) {
    for (int segmentCount = 0; segmentCount < 10000000; segmentCount += 100000) {
        for (int offsetMs = -1000; offsetMs < 11000; offsetMs += 1000) {
            SCOPED_TRACE(testing::Message() << "testToMilliseconds : segmentCount = " << segmentCount
                << " offsetMs = " << offsetMs);
            if (offsetMs >= 0 || segmentCount != 0) {
                SegmentIdAndOffsetMs v(segmentCount, offsetMs, 10000);
                abr::porting::uint64_t expected = static_cast<abr::porting::uint64_t>(segmentCount) * 10000;
                if (offsetMs < 0) {
                    expected -= (offsetMs * -1);
                } else {
                    expected += offsetMs;
                }
                if(v.toMilliseconds() != expected){
                    EXPECT_EQ(expected, v.toMilliseconds());
                }
            }
        }
    }
}

TEST_F(SegmentIdAndOffsetMsTest, testOperatorLess) {
    SegmentIdAndOffsetMs v1(0, 1000);
    SegmentIdAndOffsetMs v2(1, -1, 1000);
    SegmentIdAndOffsetMs v3(1, 0, 1000);
    SegmentIdAndOffsetMs v4(1, 1, 1000);

    EXPECT_FALSE((v1 < v1));
    EXPECT_LT(v1, v2);
    EXPECT_LT(v2, v3);
    EXPECT_LT(v3, v4);
    EXPECT_FALSE((v4 < v3));
    EXPECT_FALSE((v3 < v2));
    EXPECT_FALSE((v2 < v1));

    SegmentIdAndOffsetMs v5(0x7fffffffL, 1000);
    SegmentIdAndOffsetMs v6 = v5 + 1;
    SegmentIdAndOffsetMs v7 = v5 + v6;
    SegmentIdAndOffsetMs v8 = v6 + v6;

    EXPECT_LT(v5, v6);
    EXPECT_LT(v6, v7);
    EXPECT_LT(v7, v8);

    EXPECT_FALSE((v8 < v7));
    EXPECT_FALSE((v7 < v6));
    EXPECT_FALSE((v6 < v5));
}

TEST_F(SegmentIdAndOffsetMsTest, testOperatorGreater) {
    SegmentIdAndOffsetMs v1(0, 1000);
    SegmentIdAndOffsetMs v2(1, -1, 1000);
    SegmentIdAndOffsetMs v3(1, 0, 1000);
    SegmentIdAndOffsetMs v4(1, 1, 1000);

    EXPECT_FALSE((v1 > v1));
    EXPECT_GT(v2, v1);
    EXPECT_GT(v3, v2);
    EXPECT_GT(v4, v3);
    EXPECT_FALSE((v3 > v4));
    EXPECT_FALSE((v2 > v3));
    EXPECT_FALSE((v1 > v2));

    SegmentIdAndOffsetMs v5(0x7fffffffL, 1000);
    SegmentIdAndOffsetMs v6 = v5 + 1;
    SegmentIdAndOffsetMs v7 = v5 + v6;
    SegmentIdAndOffsetMs v8 = v6 + v6;

    EXPECT_GT(v6, v5);
    EXPECT_GT(v7, v6);
    EXPECT_GT(v8, v7);

    EXPECT_FALSE((v7 > v8));
    EXPECT_FALSE((v6 > v7));
    EXPECT_FALSE((v5 > v6));
}

TEST_F(SegmentIdAndOffsetMsTest, testOperatorPlusUint64) {
    SegmentIdAndOffsetMs v1(1000, 1000);
    
    SegmentIdAndOffsetMs v2 = v1 + 2222;
    EXPECT_EQ(3U, v2.m_segmentId);
    EXPECT_EQ(static_cast<long>(222), v2.m_offsetMs);

    v2 = v1 + 0x80000000ULL;
    EXPECT_EQ(static_cast<unsigned long>((0x80000000ULL + 1000ULL) / 1000), v2.m_segmentId);
    EXPECT_EQ(static_cast<long>((0x80000000ULL + 1000ULL) % 1000), v2.m_offsetMs);

    v2 = v1 + 0x100000000ULL;
    EXPECT_EQ(static_cast<unsigned long>((0x100000000ULL + 1000ULL) / 1000), v2.m_segmentId);
    EXPECT_EQ(static_cast<long>((0x100000000ULL + 1000ULL) % 1000), v2.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testOperatorMinusUint64) {
    SegmentIdAndOffsetMs v1(0xffffffff, 3000, 5000);
    SegmentIdAndOffsetMs v2 = v1 - 4000;
    EXPECT_EQ(static_cast<unsigned long>(0xfffffffe), v2.m_segmentId);
    EXPECT_EQ(static_cast<long>(4000), v2.m_offsetMs);

    v2 = v1 - 0x80000000ULL;
    EXPECT_EQ(static_cast<unsigned long>(((0xFFFFFFFFULL * 5000ULL + 3000) - 0x80000000ULL) / 5000ULL), v2.m_segmentId);
    EXPECT_EQ(static_cast<long>(((0xFFFFFFFFULL * 5000ULL + 3000) - 0x80000000ULL) % 5000ULL), v2.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testOperatorMinusSegmentIdAndOffsetMs) {
    SegmentIdAndOffsetMs v1(1000, 500, 1000);
    SegmentIdAndOffsetMs v2(700, 300, 1000);
    SegmentIdAndOffsetMs v3(699, 700, 1000);

    SegmentIdAndOffsetMs result(v1 - v2, 1000);
    EXPECT_EQ(static_cast<unsigned long>(300), result.m_segmentId);
    EXPECT_EQ(static_cast<long>(200), result.m_offsetMs);

    result = SegmentIdAndOffsetMs(v1 - v3, 1000);
    EXPECT_EQ(static_cast<unsigned long>(300), result.m_segmentId);
    EXPECT_EQ(static_cast<long>(800), result.m_offsetMs);

    result = SegmentIdAndOffsetMs(v2 - v3, 1000);
    EXPECT_EQ(static_cast<unsigned long>(0), result.m_segmentId);
    EXPECT_EQ(static_cast<long>(600), result.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testSegmentMemberIncrement) {
    SegmentIdAndOffsetMs v(1000, 500, 1000);
    v.m_segmentId += 101;
    EXPECT_EQ(static_cast<unsigned long>(1101), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(500), v.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testSegmentMemberDecrement) {
    SegmentIdAndOffsetMs v(1000, 500, 1000);
    v.m_segmentId -= 101;
    EXPECT_EQ(static_cast<unsigned long>(899), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(500), v.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testOffsetMemberIncrement) {
    SegmentIdAndOffsetMs v(1000, 500, 1000);
    v.m_offsetMs += 100;
    EXPECT_EQ(static_cast<unsigned long>(1000), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(600), v.m_offsetMs);
    v.m_offsetMs += 550;
    EXPECT_EQ(static_cast<unsigned long>(1001), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(150), v.m_offsetMs);
    v.m_offsetMs += 10050;
    EXPECT_EQ(static_cast<unsigned long>(1011), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(200), v.m_offsetMs);
    v.m_offsetMs += -100;
    EXPECT_EQ(static_cast<unsigned long>(1011), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(100), v.m_offsetMs);
}

TEST_F(SegmentIdAndOffsetMsTest, testOffsetMemberDecrement) {
    SegmentIdAndOffsetMs v(1000, 500, 1000);
    v.m_offsetMs -= 100;
    EXPECT_EQ(static_cast<unsigned long>(1000), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(400), v.m_offsetMs);
    v.m_offsetMs -= 550;
    EXPECT_EQ(static_cast<unsigned long>(999), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(850), v.m_offsetMs);
    v.m_offsetMs -= 10050;
    EXPECT_EQ(static_cast<unsigned long>(989), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(800), v.m_offsetMs);
    v.m_offsetMs -= -100;
    EXPECT_EQ(static_cast<unsigned long>(989), v.m_segmentId);
    EXPECT_EQ(static_cast<long>(900), v.m_offsetMs);
}

}
