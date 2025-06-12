#include "BandwidthPolicyTest.h"
#include "Casts.h"
#include "ConsumerCallback.h"
#include "LabelStreams.h"

namespace abr {

/**
 * A struct for the ABR session configuration options.
 */
ConfigStruct::ConfigStruct(short ptsBurstAdaptationMs) {
    memset(&m_config, 0, sizeof(m_config));
    m_config._afterChangeTuneTimeMs = 600;
    m_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config._ptsBurstAdaptationMs = ptsBurstAdaptationMs;
}


BandwidthPolicyTest::BandwidthPolicyTest(short ptsBurstAdaptationMs) :
    m_config(ptsBurstAdaptationMs),
    m_sc(0),
    m_dc(m_sc),
    m_myPolicy(m_sc, m_dc, m_config.m_config, false),
    m_cc(0, 4, 5),
    m_interRequestTime(0)
{
    porting::list<unsigned long> bitrates;
    bitrates.push_back(100);
    bitrates.push_back(200);
    bitrates.push_back(500);
    bitrates.push_back(1000);
    bitrates.push_back(1500);
    bitrates.push_back(2000);

    porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels;
    for(porting::list<unsigned long>::const_iterator iter = bitrates.begin();
        iter != bitrates.end(); ++iter) {

        ABR_SUBCHANNEL_DETAIL subchan;
        subchan._bitrate = *iter;
        subchan._canBeSelected = 1;
        subchan._horizontalRes = 704;
        subchan._verticalRes = 576;
        subchannels.push_back(subchan);

    }

    m_myPolicy.setSubchannelBitrates(subchannels, 1000);
}

    enum {
        LIVE_MAX_CHUNK_USAGE = 4,
    };


/* Even though the test fixture is a friend to BandwidthPolicy, the
sub-tests are not, so they need accessor functions to test things... */
BandwidthPolicyState BandwidthPolicyTest::getState (BandwidthPolicy &p) {
    return p.m_bandwidthPolicyState;
}

unsigned long BandwidthPolicyTest::getEstimatedFileSizeInBits (BandwidthPolicy &p) {
    return p.getEstimatedFileSizeInBits();
}

DurationMs BandwidthPolicyTest::getCurrentEstimatedDLTimeMs(BandwidthPolicy &p, const BitsPerSecond averageTransferRate) {
    return p.getCurrentEstimatedDLTimeMs(averageTransferRate);
}

BitsPerSecond BandwidthPolicyTest::getAverageTransferRate(BandwidthPolicy &p) {
    return p.getAverageTransferRate();
}

void BandwidthPolicyTest::setWasEarlyTimeout(BandwidthPolicy &p, bool isEarly) {
    p.m_wasEarlyTimeout = isEarly;
}

void BandwidthPolicyTest::setMoreAccurateDurationMs(BandwidthPolicy &p, DurationMs dur) {
    p.m_moreAccurateDurationMs = dur;
}

void BandwidthPolicyTest::setAfterChangeTuneTimeMs (BandwidthPolicy &p, DurationMs time) {
    p.m_afterChangeTuneTimeMs = time;
}

void BandwidthPolicyTest::getOptimumSubchannel(BandwidthPolicy &p, const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate, const bool isLastChunk) {
    p.getOptimumSubchannel(timeForDownloadMs, averageTransferRate, isLastChunk);
}

bool BandwidthPolicyTest::isHighestBitrate(BandwidthPolicy &p) {
    return p.isHighestBitrate();
}

bool BandwidthPolicyTest::isLowestBitrate(BandwidthPolicy &p) {
    return p.isLowestBitrate();
}

bool BandwidthPolicyTest::isChannelChangeDeadlineSet(BandwidthPolicy &p) {
    return (0 != p.m_channelChangeDeadline);
}

void BandwidthPolicyTest::setObservedRate(){

    ConsumerStatusCallback *csc = 0;
    m_myPolicy.setObservedTransferRate(1200000, 25, csc);

}

TEST_F(BandwidthPolicyTest, brNoChannelChange){
    setObservedRate();
    m_myPolicy.setBufferDurationMs(6000, 0);
      
    // Initial tune should give the lowest bitrate.
    SubChannel result = m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE, getState(m_myPolicy));
    EXPECT_STREQ("100", Label::getBitrateAsStr(result.getLabelledBitrate()).c_str());
    EXPECT_EQ(100000, Label::getBitrate(result.getLabelledBitrate()));
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());
}

TEST_F(BandwidthPolicyTest, brAfterChannelChange){
    setObservedRate();
    setAfterChangeTuneTimeMs(m_myPolicy, 900);
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000); 
    }

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE, getState(m_myPolicy));

    // We must query at least one chunk to move from initial tune to channel change.
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();
    
    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);

    EXPECT_EQ(BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK, getState(m_myPolicy));
    EXPECT_EQ(500000, result.getLabelledBitrateAsbps());
}

TEST_F(BandwidthPolicyTest, getLowestBR){
    setObservedRate();
    for(int i =0; i<10;++i) {
        m_myPolicy.setObservedTransferRate(1, 100, 0);
    }
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000); 
    }

    m_myPolicy.setBufferDurationMs(6000, 0);

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE, getState(m_myPolicy));

    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE_3RD_CHUNK, getState(m_myPolicy));

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(BandwidthPolicyState::NORMAL_PLAYBACK, getState(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getHighestBR){
    setObservedRate();
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000); 
    }

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE, getState(m_myPolicy));

    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(2000000, result.getLabelledBitrateAsbps());

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE_3RD_CHUNK, getState(m_myPolicy));

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(BandwidthPolicyState::NORMAL_PLAYBACK, getState(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, checkChunkSizeEstimation) {
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);

    m_myPolicy.setEstimatedSegmentDuration(9500);
    m_myPolicy.setSubchannelBitrates(available, 1000);
    
    // Checking segment size without an observed bitrate should give a result
    // based on the nominal bitrate.
    EXPECT_EQ(1187500U, m_myPolicy.getCurrentBitrateEstimatedSegmentSizeBytes());

    // Add a bitrate of 0, which should be ignored so we should get back the nominal size again.    
    m_myPolicy.setContentBitrate(Label::fromBitrate(subchan._bitrate), 0);
    EXPECT_EQ(1187500U, m_myPolicy.getCurrentBitrateEstimatedSegmentSizeBytes());
    
    //A 9.5 second segment of 1.000007b/s should result in 1187508 bytes
    m_myPolicy.setContentBitrate(Label::fromBitrate(subchan._bitrate), 1000007);

    const unsigned long estimate = m_myPolicy.getCurrentBitrateEstimatedSegmentSizeBytes();
    const unsigned long secondEstimate = getEstimatedFileSizeInBits(m_myPolicy);

    EXPECT_EQ(1187508U, estimate);
    EXPECT_EQ(saturating_cast<unsigned long>(estimate), (secondEstimate >> 3));
}

TEST_F(BandwidthPolicyTest, checkDurationCalculation) {
    static const DurationMs edgeCases = 1234;
    m_myPolicy.setEstimatedSegmentDuration(edgeCases);

    {
        //Quite small
        EXPECT_EQ( 1000, m_myPolicy.calculateDurationMs(1024 * 8, 1024));
        //Quite large
        EXPECT_EQ( 10000, m_myPolicy.calculateDurationMs(1500999 * 8, 15009990));
        //Very small (previously broken)
        EXPECT_EQ( 992, m_myPolicy.calculateDurationMs(999, 999 / 8));
        //zero
        EXPECT_EQ( edgeCases, m_myPolicy.calculateDurationMs(0, 2323423424UL));
        //unknown length
        EXPECT_EQ( edgeCases, m_myPolicy.calculateDurationMs(2000000, -1));
    }

}

TEST_F(BandwidthPolicyTest, checkEstimatedDownloadTime) {
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);
    m_myPolicy.setSubchannelBitrates(available, 1000);

    {
        //Default state is initialised with 2s segment duration, no early timeout
        EXPECT_EQ( 500, getCurrentEstimatedDLTimeMs(m_myPolicy, 4000000));
        //Specifying zero bitrate mustn't crash and will return assuming 1b/s
        EXPECT_EQ( 2000000000, getCurrentEstimatedDLTimeMs(m_myPolicy, 0));
        //Modifying the estimated segment duration to be very large and specifying zero bitrate should be capped to the largest positive value
        m_myPolicy.setEstimatedSegmentDuration(30000);
        EXPECT_EQ( porting::numeric_limits<DurationMs>::max(), getCurrentEstimatedDLTimeMs(m_myPolicy, 0));
        //In an early timeout scenario, there's a better estimate of duration so the bad estimate will be ignored
        m_myPolicy.setEstimatedSegmentDuration(3000);
        setWasEarlyTimeout(m_myPolicy, true);
        setMoreAccurateDurationMs(m_myPolicy, 2500);
        EXPECT_EQ( 1000, getCurrentEstimatedDLTimeMs(m_myPolicy, 2500000));
        //The timeout will be reset and the original estimate shall apply
        setWasEarlyTimeout(m_myPolicy, false);
        EXPECT_EQ( 2000, getCurrentEstimatedDLTimeMs(m_myPolicy, 1500000));
        //Setting the observed chunk duration will update the ongoing average
        for(int x=1;x<=10;++x) {
            m_myPolicy.setObservedChunkDurationMs(x * 1000);
        }
        EXPECT_EQ( 1000, getCurrentEstimatedDLTimeMs(m_myPolicy, 5500000));
        //Adapting the observed subchannel rate will update the average too
        //Average of 3Mb/s content acquired at 1.5Mb/s will take 2s
        m_myPolicy.setEstimatedSegmentDuration(2000);
        for(int x=1;x<=5;++x) {
            porting::string br(Label::fromBitrate(available.front()._bitrate));
            m_myPolicy.setContentBitrate(br, x * 1000000);
        }
        EXPECT_EQ( 4000, getCurrentEstimatedDLTimeMs(m_myPolicy, 1500000));
    }

}

TEST_F(BandwidthPolicyTest, checkObservedTransferRateAverage) {
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);
    m_myPolicy.setSubchannelBitrates(available, 1000);

    struct Catcher : public ConsumerStatusCallback {
        virtual void handleStatusNotification(const ABR_STATUS status) {
            m_last = status;
        }
        virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
        }
        virtual int checkUrlProximity(const char *url, int *localThreshold) {
            return 0;
        }
        virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
            return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
        }
        ABR_STATUS m_last;
        Catcher() : m_last(ABR_STATUS_NOT_A_PROBLEM) {
        }
    } myCatcher;

    {
        //Once the history is filled up with zero bitrates, the status will update to being too low
        for(int x=0;x<10;++x) {
            EXPECT_EQ( ABR_STATUS_NOT_A_PROBLEM, myCatcher.m_last);
            m_myPolicy.setObservedTransferRate(1, 1000, &myCatcher);
        }
        EXPECT_EQ( ABR_STATUS_BANDWIDTH_TOO_LOW, myCatcher.m_last);
        EXPECT_EQ( 1, getAverageTransferRate(m_myPolicy));
        //Once the average climbs above the lowest bitrate (of 1Mb/s), the status will change again
        for(int x=0;x<10;++x) {
            EXPECT_EQ( ABR_STATUS_BANDWIDTH_TOO_LOW, myCatcher.m_last);
            m_myPolicy.setObservedTransferRate(1000000, 10, &myCatcher);
        }
        EXPECT_EQ( ABR_STATUS_BANDWIDTH_OK, myCatcher.m_last);
        EXPECT_EQ( 1000000, getAverageTransferRate(m_myPolicy));
        //A drop of 1/3 will result in the history being discarded
        m_myPolicy.setObservedTransferRate(333333, 30, &myCatcher);
        EXPECT_EQ( 333333, getAverageTransferRate(m_myPolicy));
    }

}


TEST_F(BandwidthPolicyTest, checkRemoveBandwidthWithLeftovers) {

    setObservedRate();
    m_myPolicy.removeSubchannel(Label::fromBitrate(100UL));
    // Initial tune returns the lowest. After removing the previous lowest, this should return what was originally the second lowest.
    EXPECT_STREQ("200", Label::getBitrateAsStr(m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime).getLabelledBitrate()).c_str());
}


TEST_F(BandwidthPolicyTest, checkRemoveLastBandwidth){
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);

    m_myPolicy.setSubchannelBitrates(available, 1000);

    m_myPolicy.removeSubchannel(Label::fromBitrate(subchan._bitrate));
    // there should be no more valid subchannels left
    EXPECT_FALSE(m_myPolicy.onValidSubchannel());

}

TEST_F(BandwidthPolicyTest, getOptimumHigh) {
    setObservedRate();
    getOptimumSubchannel(m_myPolicy, 4000, 2000000, false);
    EXPECT_TRUE(isHighestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumLow) {
    setObservedRate();
    getOptimumSubchannel(m_myPolicy, 1000, 900, false);
    EXPECT_TRUE(isLowestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumNegative) {
    setObservedRate();
    getOptimumSubchannel(m_myPolicy, -5000, 1000000, false);
    EXPECT_TRUE(isLowestBitrate(m_myPolicy));
}

// class to test policy with non-zero ptsBurstAdaptationMs
class BandwidthPolicyTestPtsBurst : public BandwidthPolicyTest
{
public:
    BandwidthPolicyTestPtsBurst() : BandwidthPolicyTest(15000)
    {
    }
};

TEST_F(BandwidthPolicyTestPtsBurst, getBufferDurationCalc) {
    // at start, expect just the ptsBurstAdaptationMs as the duration
    m_sc.m_now = 9000; // start clock with non-zero value so m_firstValidDeliveryClockSeenTime is set
    EXPECT_EQ(m_config.m_config._ptsBurstAdaptationMs, m_myPolicy.getBufferDuration());
    // want to move time along
    m_sc.m_now += 1000;
    EXPECT_EQ(m_config.m_config._ptsBurstAdaptationMs - 1000/30, m_myPolicy.getBufferDuration());
    m_sc.m_now += m_config.m_config._ptsBurstAdaptationMs * 50;
    EXPECT_EQ(0, m_myPolicy.getBufferDuration());
}

struct bitrateExpectation {
    DurationMs m_bufferDuration;
    BitsPerSecond m_transferRate;
    BitsPerSecond m_expectedBandwidth;
    int m_expectTimeout;
    int m_duration;
    BandwidthPolicy::TimeoutReason m_timeoutReason;

    bitrateExpectation(DurationMs bufferDuration, 
                       BitsPerSecond transferRate,
                       BitsPerSecond expectedBandwidth,
                       int expectTimeout) :
        m_bufferDuration(bufferDuration),
        m_transferRate(transferRate),
        m_expectedBandwidth(expectedBandwidth),
        m_expectTimeout(expectTimeout),
        m_duration(2000),
        m_timeoutReason(BandwidthPolicy::TIMEOUT_NONE)
    {
    }
};

struct maxTferRate : bitrateExpectation {
    maxTferRate() : bitrateExpectation(6000, 2500000, 2000000, -1)
    {
    }
};

struct minTferRate : bitrateExpectation {
    minTferRate() : bitrateExpectation(5000, 125000, 100000, -1)
    {
    }
};

struct bitrateTest {
    porting::vector<bitrateExpectation> m_bitrateExpectations;
};

struct maxBitrateTest :  bitrateTest {
    maxBitrateTest()
    {
        // Start off with a vector of maximum transfers.
        m_bitrateExpectations = porting::vector<bitrateExpectation>(10, maxTferRate());
        // The first few transfers have a lower bitrate due to the buffer level which is set as 1.5 chunk durations.
        // The check of the expected bandwidth happens *after* the transfer has completed.
        // The first transfer will have a buffer of 2000 and will use the minimum bitrate.
        m_bitrateExpectations[0].m_bufferDuration = 0;
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        
        // The next transfer will be made using a higher bandwidth.
        m_bitrateExpectations[1].m_bufferDuration = 2000;
        m_bitrateExpectations[1].m_expectedBandwidth = 2000000;

        m_bitrateExpectations[2].m_bufferDuration = 4000;
        // Subsequent transfers should then be at the highest bitrate
    }
};

struct minBitrateTest : bitrateTest {
    minBitrateTest()
    {
        // A vector of minimum transfers - we don't expect to try and use any higher bitrates
        m_bitrateExpectations = porting::vector<bitrateExpectation>(10, minTferRate());
        m_bitrateExpectations[0].m_bufferDuration = 0;
        m_bitrateExpectations[1].m_bufferDuration = 2000;
        m_bitrateExpectations[2].m_bufferDuration = 4000;
    }
};

struct bitrateDropTest : bitrateTest {
    bitrateDropTest()
    {
        // Start off with a few transfers at the max rate
        m_bitrateExpectations = porting::vector<bitrateExpectation>(2, maxTferRate());
        // First transfer will always be at the lowest bitrate
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        // A Transfer just below the chosen bitrate should not cause a drop in selected bandwidth so long as 
        // there is sufficient data in the buffer.
        bitrateExpectation brExpectation(5000, 1950000, 2000000, -1);
        m_bitrateExpectations.push_back(brExpectation);
        // Pump the average back up a bit
        for (int i = 0; i < 5; i++ ) {
            m_bitrateExpectations.push_back(maxTferRate()); 
        }
        // Now a transfer below the max rate to nudge the decision to go 1 bitrate lower - it should then stay there.
        // The bitrate drop is more than 1/3 of the average, so the average gets reset to 0.
        brExpectation.m_transferRate = 1800000;
        brExpectation.m_expectedBandwidth = 1500000;
        m_bitrateExpectations.push_back(brExpectation);
        // Make sure the buffer is not large enough to allow a jump back up to 2000000;
        brExpectation.m_bufferDuration = 4500;
        for (int i = 0; i < 4; i++ ) {
            m_bitrateExpectations.push_back(brExpectation);
        }
        // Now reduce the amount of data buffered to trigger another drop in bitrate
        // a 1.5 Mbps 2 sec segment at 1.8 Mbps would take 1666.6 ms to transfer, so 
        // reduce the buffer time to 4000 and the rate should drop again.
        brExpectation.m_bufferDuration = 4000;
        brExpectation.m_expectedBandwidth = 1000000;
        m_bitrateExpectations.push_back(brExpectation);
    }
};

struct bitrateRiseTest : bitrateTest {
    bitrateRiseTest() 
    {
        // Start off with a transfers at the minimum rate.
        m_bitrateExpectations = porting::vector<bitrateExpectation>(1, minTferRate());
        // Nudge up the bitrate to just below the next bitrate.
        //  With a small buffer we will not go up a bitrate if we can't do the next
        //  transfer back at the current bitrate.
        bitrateExpectation brExpectation(2500, 190000, 100000, -1);
        m_bitrateExpectations.push_back(brExpectation);
        //  With a larger buffer we will go up a bitrate because we have enough time
        //  buffered to then complete the next transfer at the previous rate.
        brExpectation.m_bufferDuration = 6000;
        brExpectation.m_expectedBandwidth = 200000;
        for (int i = 0; i < 2; i++ ) {
            m_bitrateExpectations.push_back(brExpectation);
        }
        // Now whack up the bitrate and go to a higher bitrate.
        brExpectation.m_transferRate = 400000;
        brExpectation.m_expectedBandwidth = 200000;
        m_bitrateExpectations.push_back(brExpectation);
    }
};

struct bitrateTimeoutTest : bitrateTest {
    bitrateTimeoutTest() 
    {
        // Start off with a transfer at the minimum rate.
        bitrateExpectation brExpectation1stChunk(2000, 125000, 100000, -1);
        m_bitrateExpectations.push_back(brExpectation1stChunk);

        bitrateExpectation brExpectation2ndChunk(4000, 125000, 100000, -1);
        m_bitrateExpectations.push_back(brExpectation2ndChunk);

        // Now whack up the bitrate and the library should decide to timeout to go up to a higher bitrate.
        // Average bitrate will be (((325000 * 2) + 2500000) / 3) = 3150000.
        // We have an allowed download time of 5000 - 2000 / 3 * 2 = 3667 ms, so we choose 2000000 which will take ~1270 ms.
        bitrateExpectation brExpectation(6000, 3500000, 2000000, -1);
        brExpectation.m_expectTimeout = 0;
        brExpectation.m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_HIGHER_BW;
        m_bitrateExpectations.push_back(brExpectation);

        brExpectation.m_expectedBandwidth = 2000000;
        brExpectation.m_expectTimeout = -1;
        brExpectation.m_timeoutReason = BandwidthPolicy::TIMEOUT_NONE;
        m_bitrateExpectations.push_back(brExpectation);

        // Next we will lower the bitrate and the buffer level to trigger a timeout part way through the transfer
        // After the first 1/3 we will have transferred 0 bytes in 1111 ms, which leaves about 380 ms to do the 
        // rest of the transfer, so we bomb down to the lowest bitrate.
        brExpectation.m_transferRate = 900000;
        brExpectation.m_expectedBandwidth = 100000;
        brExpectation.m_bufferDuration = 4000;
        brExpectation.m_expectTimeout = 0;
        brExpectation.m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations.push_back(brExpectation);
    }
};

typedef ::testing::Types<maxBitrateTest, minBitrateTest, bitrateDropTest, bitrateRiseTest, bitrateTimeoutTest > myTypes;
TYPED_TEST_CASE(BandwidthPolicyTypedTest, myTypes); 
TYPED_TEST(BandwidthPolicyTypedTest, checkBitrateDecisions) {

    TypeParam theTest = this->theTest;
    DurationMs bufferLevel;
    int loopNum = 0;
    int segmentSize = static_cast<int>(theTest.m_bitrateExpectations[0].m_expectedBandwidth * (theTest.m_bitrateExpectations[0].m_duration / 1000) / 8);

    for (porting::vector<bitrateExpectation>::iterator it = theTest.m_bitrateExpectations.begin(); 
        it != theTest.m_bitrateExpectations.end(); it++, loopNum++) {
        SCOPED_TRACE(testing::Message() << "Segment " << loopNum);

        if (-1 != it->m_expectTimeout) {
            // If we want to trigger timeouts we need our segment availability to be <= 1
            while (this->m_cc.getSegmentAvailability() > 1) {
                this->m_cc.decrementAvailability(0);
            }
        } else {
            // If we don't want to trigger timeouts we need our segment availability to be > 1
            while (this->m_cc.getSegmentAvailability() <= 1) {
                this->m_cc.incrementAvailability(0);
            }
        }

        this->m_myPolicy.setBufferDurationMs(it->m_bufferDuration);
        this->m_myPolicy.setObservedTransferRate(it->m_transferRate, 10, NULL);
        this->m_myPolicy.setObservedChunkDurationMs(it->m_duration);

        // This makes sure the timeout will be based on buffer level (if there is one) rather than segemnt duration
        (void) this->m_myPolicy.getDownloadTimeout();
        
        DurationMs elapsedTime = static_cast<DurationMs>(((8 * segmentSize) / ((it->m_transferRate / 1000) * 3)));
        
        // Split each segment we deliver into 3
        for (int i = 0; i < 3; i++) {
            SCOPED_TRACE(testing::Message() << "Download chunk " << i+1);
            bufferLevel = this->m_myPolicy.getBufferDuration();
            if (bufferLevel > elapsedTime) {
                bufferLevel -= elapsedTime;
            }
            this->m_myPolicy.setBufferDurationMs(bufferLevel);
            EXPECT_EQ((i == it->m_expectTimeout), this->m_myPolicy.isTimeoutRequired(segmentSize * i / 3, elapsedTime, segmentSize,this->m_myPolicy.getUpdatedDownloadTimeout(elapsedTime) + elapsedTime, this->m_cc));
            if (i == it->m_expectTimeout) {
                EXPECT_EQ(it->m_timeoutReason, this->m_myPolicy.getTimeoutReason());
                break;
            }
        }

        if (-1 == it->m_expectTimeout) {
            // If we're not timing out early, increase the buffer level to simulate having downloaded another chunk.
            if (bufferLevel > elapsedTime) {
                bufferLevel = this->m_myPolicy.getBufferDuration() + it->m_duration;
                this->m_myPolicy.setBufferDurationMs(bufferLevel);
            }
        }

        segmentSize = static_cast<int>(it->m_expectedBandwidth * (it->m_duration / 1000) / 8);
        EXPECT_EQ( it->m_expectedBandwidth, this->m_myPolicy.getSubchannel(false, this->m_cc, this->m_interRequestTime).getLabelledBitrateAsbps());
        this->m_myPolicy.beginNextSegment();
    }
}



TEST_F(BandwidthPolicyTest, serializeTest){
    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.setEstimatedSegmentDuration(2000);

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE, getState(m_myPolicy));

    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000); 
    }
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(BandwidthPolicyState::INITIAL_TUNE_2ND_CHUNK, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);

    EXPECT_EQ(2000000, result.getLabelledBitrateAsbps());

    int length = BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE;
    char* buff = new char[length];
    

    EXPECT_EQ(0,m_myPolicy.serializeSessionStatus(buff,&length));


    for(int i =0; i<10;++i) {
        m_myPolicy.setObservedTransferRate(1, 1000, 0);
    }
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000); 
    }

    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();
    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());
    EXPECT_EQ(0,m_myPolicy.restoreSessionStatus(buff,&length));
    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(BandwidthPolicyState::CHANNEL_CHANGE_1ST_CHUNK, getState(m_myPolicy));
    EXPECT_EQ(2000000, result.getLabelledBitrateAsbps());

    delete []buff;
}

// This test covers CQ1580948. When Restoring session just before
// change to CHANNEL_CHANGE_SUBSEQUENT_CHUNKS state, the bitrate 
// should not drop to the lowest available.
TEST_F(BandwidthPolicyTest, RestoreJustBeforeChangeToSubsequentStateShouldNotDropRate){

    // AfterChangeTuneTimeMs configuration value is taken into account in calculations
    setAfterChangeTuneTimeMs(m_myPolicy, 600);

    m_myPolicy.setObservedTransferRate(500000, 1, 0);
    m_myPolicy.setObservedTransferRate(500000, 1, 0);
    m_myPolicy.setObservedTransferRate(500000, 1, 0);

    // Buffer size should not be 0 to simulate the CQ
    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000);
    }

    // channel change to go to CHANNEL_CHANGE_1ST_CHUNK
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();
    m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);

    // serialize state to restore it later
    int length = BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE;
    char* buff = new char[length];
    m_myPolicy.serializeSessionStatus(buff,&length);

    for(int i =0; i<10;++i) {
        m_myPolicy.setObservedTransferRate(1, 1000, 0);
    }
    // Buffer size should not be 0 to simulate the CQ
    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000);
    }

    // Restore session
    EXPECT_EQ(0,m_myPolicy.restoreSessionStatus(buff,&length));
    EXPECT_FALSE(isChannelChangeDeadlineSet(m_myPolicy));

    // channel change
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();
    // channelChangeDeadline should be set
    EXPECT_TRUE(isChannelChangeDeadlineSet(m_myPolicy));

    m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    // Bitrate should not drop to lowest
    EXPECT_FALSE(m_myPolicy.isLowestBitrate());

    delete []buff;
}


}   // namespace abr


