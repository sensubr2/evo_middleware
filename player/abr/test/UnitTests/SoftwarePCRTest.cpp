#include "SoftwarePCRTest.h"

#include <iostream>

#include "GtestHelper.h"

namespace abr {

// 1 second is a small, tolerated PCR jump.
const iso13818_1::PCR SoftwarePCRTest::m_smallJumpPcr = iso13818_1::PCR().fromMilliseconds(1000);
// 10 seconds is a larger, correctable jump.
const iso13818_1::PCR SoftwarePCRTest::m_bigJumpPcr = iso13818_1::PCR().fromMilliseconds(10000);


TEST_F(SoftwarePCRTest, continuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, zeroJumpForwardContinuous) {

    iso13818_1::PCR currPcrValue(0);

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
    }
    
    currPcrValue = m_bigJumpPcr;
    iso13818_1::PCR expectedPcrValue(0);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousSmallJumpForwardContinuous) {

    iso13818_1::PCR currPcrValue(100000);

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }
    
    currPcrValue += m_smallJumpPcr;
    iso13818_1::PCR expectedPcrValue = currPcrValue;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
	    currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
	    expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousBigJumpForwardContinuous) {

    iso13818_1::PCR currPcrValue(1000000000);

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        if (count) {
            currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        }
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
    }
    
    iso13818_1::PCR expectedPcrValue = currPcrValue + iso13818_1::PCR().fromMilliseconds(50);
    currPcrValue += m_bigJumpPcr;

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        iso13818_1::PCR v = softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100));
        EXPECT_EQ(expectedPcrValue, v) << "expect " << expectedPcrValue.getValue() << ", got " << v.getValue() << ", diff=" << (v - expectedPcrValue).toMilliseconds() << "ms" << std::endl;
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }
}

TEST_F(SoftwarePCRTest, continuousPcrJoltContinuous) {

    iso13818_1::PCR currPcrValue(100000);

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }
    
    currPcrValue -= m_smallJumpPcr;
    iso13818_1::PCR expectedPcrValue = currPcrValue;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousBigJumpBackwardsContinous) {

    iso13818_1::PCR currPcrValue(100000);

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        if (count) {
            currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        }
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
    }
    
    iso13818_1::PCR expectedPcrValue = currPcrValue + iso13818_1::PCR().fromMilliseconds(50);
    currPcrValue -= m_bigJumpPcr;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, jumpetyJumpJump) {

    iso13818_1::PCR currPcrValue(100000);
    iso13818_1::PCR expectedPcrValue = currPcrValue;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        switch (count) {
            case 100: currPcrValue += m_bigJumpPcr; break; // big forwards
            case 200: currPcrValue += m_bigJumpPcr; break; // big forwards
            case 300: currPcrValue -= m_bigJumpPcr; break; // big backwards
            case 400: currPcrValue -= m_bigJumpPcr; break; // big backwards
            case 500: currPcrValue += m_bigJumpPcr; break; // big forwards
            case 501: currPcrValue -= m_bigJumpPcr; break; // big backwards
            case 502: currPcrValue += m_bigJumpPcr; break; // big forwards
            case 503: currPcrValue -= m_bigJumpPcr; break; // big backwards
            case 504: currPcrValue += m_bigJumpPcr; break; // big forwards
            default: currPcrValue += iso13818_1::PCR().fromMilliseconds(50); break;
        }
    }
    
    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousChunkLossContinuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

    // Simulate a 5 second chunk loss.
    softwarePcr.notifyChunksLost(1, 5000);

    // Next PCR to be incremented by chunk loss amount + pcr gap.
    currPcrValue += iso13818_1::PCR().fromMilliseconds(5050);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousMultipleChunkLossContinuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

    // Simulate 5 consecutive 5 second chunk losses.
    softwarePcr.notifyChunksLost(1, 5000);
    softwarePcr.notifyChunksLost(1, 5000);
    softwarePcr.notifyChunksLost(3, 5000);

    // Expect next PCR to be incremented by chunk loss amount + pcr gap.
    currPcrValue += iso13818_1::PCR().fromMilliseconds(25050);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousChunkLossSmallJumpForwardContinuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

    // Simulate a 5 second chunk loss.
    softwarePcr.notifyChunksLost(1, 5000);

    // Expect next PCR to be incremented by chunk loss amount + pcr gap.
    currPcrValue += iso13818_1::PCR().fromMilliseconds(5000) + m_smallJumpPcr;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousChunkLossSmallJumpBackwardsContinuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

    // Simulate a 5 second chunk loss.
    softwarePcr.notifyChunksLost(1, 5000);

    // Expect next PCR to be incremented by chunk loss amount + pcr gap.
    currPcrValue += iso13818_1::PCR().fromMilliseconds(5000) - m_smallJumpPcr;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousChunkLossBigJumpForwardsContinuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        if (count) {
            currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        }
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
    }

    // Simulate a 5 second chunk loss.
    softwarePcr.notifyChunksLost(1, 5000);

    // Expect next PCR to be incremented by chunk loss amount + pcr gap.
    iso13818_1::PCR expectedPcrValue = currPcrValue + iso13818_1::PCR().fromMilliseconds(5050);
    currPcrValue += iso13818_1::PCR().fromMilliseconds(5000) + m_bigJumpPcr;

    for (int count = 0; count < 10; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, continuousChunkLossBigJumpBackwardsContinuous) {

    iso13818_1::PCR currPcrValue(1000);

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        if (count) {
            currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        }
        EXPECT_EQ(currPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
    }

    // Simulate a 5 second chunk loss.
    softwarePcr.notifyChunksLost(1, 5000);

    // Expect next PCR to be incremented by chunk loss amount + pcr gap.
    iso13818_1::PCR expectedPcrValue = currPcrValue + iso13818_1::PCR().fromMilliseconds(5050);
    currPcrValue += iso13818_1::PCR().fromMilliseconds(5000) - m_bigJumpPcr;

    for (int count = 0; count < 1000; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_EQ(expectedPcrValue, softwarePcr.convertPCR(currPcrValue, iso13818_1::PCR().fromMilliseconds(100)));
        currPcrValue += iso13818_1::PCR().fromMilliseconds(50);
        expectedPcrValue += iso13818_1::PCR().fromMilliseconds(50);
    }

}

TEST_F(SoftwarePCRTest, pcrToHexString) {
    EXPECT_EQ(porting::string("0x0000000000000000"), iso13818_1::PCR(0).toHexString());
    EXPECT_EQ(porting::string("0x0000000000000001"), iso13818_1::PCR(1).toHexString());

    EXPECT_EQ(porting::string("0x0000000000000007"), iso13818_1::PCR(7).toHexString());
    EXPECT_EQ(porting::string("0x0000000000000008"), iso13818_1::PCR(8).toHexString());
    EXPECT_EQ(porting::string("0x0000000000000009"), iso13818_1::PCR(9).toHexString());

    
    EXPECT_EQ(porting::string("0x0000000010000000"), iso13818_1::PCR(0x10000000).toHexString());
    EXPECT_EQ(porting::string("0x0000000100000000"), iso13818_1::PCR(0x100000000ULL).toHexString());
    EXPECT_EQ(porting::string("0xFFFFFFFFFFFFFFFF"), iso13818_1::PCR(0xFFFFFFFFFFFFFFFFULL).toHexString());

}

} // namespace abr

