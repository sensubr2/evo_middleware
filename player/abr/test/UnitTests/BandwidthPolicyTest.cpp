#include "BandwidthPolicyTest.h"
#include "Casts.h"
#include "ConsumerCallback.h"
#include "LabelStreams.h"

namespace abr {

/**
 * A struct for the ABR session configuration options.
 */
ConfigStruct::ConfigStruct(short ptsBurstAdaptationMs, int tuneTime, int lowerBound, int minBuffered) {
    memset(&m_config, 0, sizeof(m_config));
    m_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config._ptsBurstAdaptationMs = ptsBurstAdaptationMs;
    m_config._strategyType = ABR_STRATEGY_SELFISH;

    m_config._selection._tune._targetDeadlineMs = tuneTime;
    m_config._selection._tune._lowerBoundBps = lowerBound;
    m_config._selection._tune._minContentBufferedMs = minBuffered;

    m_config._selection._seek._targetDeadlineMs = tuneTime;
    m_config._selection._seek._lowerBoundBps = lowerBound;
    m_config._selection._seek._minContentBufferedMs = minBuffered;

    m_config._selection._underflow._targetDeadlineMs = tuneTime;
    m_config._selection._underflow._lowerBoundBps = lowerBound;
    m_config._selection._underflow._minContentBufferedMs = minBuffered;

    m_config._selection._transitionPoints._fillToLookaheadMs = 25000;
    m_config._selection._transitionPoints._lookaheadToFillMs = 20000;
    m_config._selection._transitionPoints._maxBufferMs = 50000;

}


BandwidthPolicyTest::BandwidthPolicyTest(short ptsBurstAdaptationMs, int tuneTime, int lowerBound, int minBuffered) :
    m_config(ptsBurstAdaptationMs, tuneTime, lowerBound, minBuffered),
    m_sc(0),
    m_dc(m_sc),
    m_myPolicy(m_sc, m_dc, m_config.m_config, m_abrCallbacks),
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
        subchan._bitrateBps = subchan._bitrate * 1000;
        subchan._canBeSelected = 1;
        subchan._horizontalRes = 704;
        subchan._verticalRes = 576;
        subchannels.push_back(subchan);

    }

    m_myPolicy.setSubchannelBitrates(subchannels, false);
    m_myPolicy.setIsUnpaced(true);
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

void BandwidthPolicyTest::getOptimumSubchannel(BandwidthPolicy &p, const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate) {
    p.getOptimumSubchannel(timeForDownloadMs, averageTransferRate);
}

bool BandwidthPolicyTest::isHighestBitrate(BandwidthPolicy &p) {
    return p.isHighestBitrate();
}

bool BandwidthPolicyTest::isLowestBitrate(BandwidthPolicy &p) {
    return p.isLowestBitrate();
}

void BandwidthPolicyTest::setObservedRate(int bitrate){
    ConsumerStatusCallback *csc = 0;
    m_myPolicy.setObservedTransferRate(bitrate, 25, csc);
}

BandwidthPolicy::SubChannels::iterator BandwidthPolicyTest::getCurrentSubchannel(BandwidthPolicy &p) {
    return p.m_currentBandwidth;
}

void BandwidthPolicyTest::configureStrategy(BandwidthPolicy& p) {
    p.configureStrategy(p.m_channelBandwidths, m_config.m_config._selection._transitionPoints._maxBufferMs);
}

void BandwidthPolicyTest::updateInterRequestTime(BandwidthPolicy& p, DurationMs newVal) {
    p.m_interRequestTime = newVal;
}

typedef BandwidthPolicyTestWithPreflightOptions<1000, 0, 4000> testWithTuneTime1000ms;
TEST_F(testWithTuneTime1000ms, selectPreFlightNoSubChannel){
    porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels;

    setObservedRate();
    m_myPolicy.setBufferDurationMs(2000, 0);
    m_myPolicy.setSegmentDurationMs(2000, false);

    m_myPolicy.setIsLive(true);
    m_myPolicy.setEstimatedSegmentDuration(2000);
    m_myPolicy.setSubchannelBitrates(subchannels, false);

    // Remove the subchannel
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

    // Initial tune should give the lowest bitrate.
    SubChannel result = m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));
}

TEST_F(testWithTuneTime1000ms, selectPreFlightHighestBitrateTest){

    setObservedRate(16000000);
    m_myPolicy.setBufferDurationMs(0, 0);
    m_myPolicy.setSegmentDurationMs(8000, false);

    m_myPolicy.setIsLive(true);
    m_myPolicy.setEstimatedSegmentDuration(8000);

    SubChannel result = m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));

    //confirm that 2mbps is selected since 1 segment(8secs) of 2mbps can be
    //downloaded in target tune time of 1sec at observed bitrate 16mbps
    EXPECT_EQ(2000000, Label::getBitrate(result.getLabelledBitrate()));
    EXPECT_EQ(2000000, result.getLabelledBitrateAsbps());

    m_myPolicy.setBufferDurationMs(8000);
    m_myPolicy.beginNextSegment();
    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

}

TEST_F(BandwidthPolicyTest, brNoChannelChange){
    setObservedRate();
    m_myPolicy.setBufferDurationMs(6000, 0);

    // Initial tune should give the lowest bitrate.
    SubChannel result = m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));
    EXPECT_EQ(100000, Label::getBitrate(result.getLabelledBitrate()));
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());
}

typedef BandwidthPolicyTestWithPreflightOptions<900, 0, 1> testWith900msTuneTime;
TEST_F(testWith900msTuneTime, brAfterChannelChange){
    setObservedRate();
    m_myPolicy.setEstimatedSegmentDuration(2000);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000);
    }

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));

    // Moving state is now based on buffer level.
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.setBufferDurationMs(2000);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    // Channel changed set to true, so move back to pre flight
    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));
    EXPECT_EQ(500000, result.getLabelledBitrateAsbps());

    // assume the first chunk made it to the delivery queue
    m_myPolicy.setBufferDurationMs(2000);

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(500000, result.getLabelledBitrateAsbps()); // bitrate selected changes depending on influence of first burst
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

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));

    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(ABR_SELECTION_STATE_BUFFER_FILL, getState(m_myPolicy));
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

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));

    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

    SubChannel result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(2000000, result.getLabelledBitrateAsbps());

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

    m_myPolicy.beginNextSegment();
    EXPECT_EQ(ABR_SELECTION_STATE_BUFFER_FILL, getState(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, checkChunkSizeEstimation) {
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._bitrateBps = subchan._bitrate * 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);

    m_myPolicy.setEstimatedSegmentDuration(9500);
    m_myPolicy.setSubchannelBitrates(available, false);

    // Checking segment size without an observed bitrate should give a result
    // based on the nominal bitrate.
    EXPECT_EQ(1187500U, m_myPolicy.getCurrentBitrateEstimatedSegmentSizeBytes());

    // Add a bitrate of 0, which should be ignored so we should get back the nominal size again.
    m_myPolicy.setContentBitrate(Label::fromBitrate(subchan), 0);
    EXPECT_EQ(1187500U, m_myPolicy.getCurrentBitrateEstimatedSegmentSizeBytes());

    //A 9.5 second segment of 1.000007b/s should result in 1187508 bytes
    m_myPolicy.setContentBitrate(Label::fromBitrate(subchan), 1000007);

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

TEST_F(BandwidthPolicyTest, checkMultiplyThenDivide64Bit) {
    int32_t sa32, sb32, sc32;
    uint32_t ua32, ub32, uc32;
    int64_t sa64, sb64, sc64;
    uint64_t ua64, ub64, uc64;

    EXPECT_EQ(1, multiplyThenDivide64Bit(-1, 1, -1));
    EXPECT_EQ(-1, multiplyThenDivide64Bit(1, 1, -1));

    sa32 = 5, sb32 = 4, sc32 = 2;
    EXPECT_EQ(10, multiplyThenDivide64Bit(sa32, sb32, sc32));

    sa32 = 0x7FFFFFFF, sb32 = 4, sc32 = 2;
    EXPECT_EQ(porting::numeric_limits<int32_t>::max(), saturating_cast<int32_t>(multiplyThenDivide64Bit(sa32, sb32, sc32)));

    sa32 = -1 * 0x40000000, sb32 = 4, sc32 = 2;
    EXPECT_EQ(porting::numeric_limits<int32_t>::min(), saturating_cast<int32_t>(multiplyThenDivide64Bit(sa32, sb32, sc32)));

    sa32 = -1 * 0x40000000, sb32 = 4, sc32 = 2;
    EXPECT_EQ(porting::numeric_limits<uint32_t>::min(), saturating_cast<uint32_t>(multiplyThenDivide64Bit(sa32, sb32, sc32)));

    ua32 = 5, ub32 = 4, uc32 = 2;
    EXPECT_EQ(10U, saturating_cast<uint32_t>(multiplyThenDivide64Bit(ua32, ub32, uc32)));

    ua32 = 0x7FFFFFFF, ub32 = 10, uc32 = 2; // Clamp to maximum.
    EXPECT_EQ(porting::numeric_limits<uint32_t>::max(), saturating_cast<uint32_t>(multiplyThenDivide64Bit(ua32, ub32, uc32)));

    sa32 = -1 * 0x40000000, ub32 = 10, uc32 = 2; // Negative result clamped to 0 by saturating cast
    EXPECT_EQ(porting::numeric_limits<uint32_t>::min(), saturating_cast<uint32_t>(multiplyThenDivide64Bit(sa32, ub32, uc32)));

    // 64 bit signed
    sa64 = 5, sb64 = 4, sc64 = 2;
    EXPECT_EQ(10, multiplyThenDivide64Bit(sa64, sb64, sc64));

    // 64 bit signed clamp to maximum
    sa64 = 0x7FFFFFFFFFFFFFFFLL, sb64 = 4, sc64 = 2;
    EXPECT_EQ(porting::numeric_limits<int64_t>::max(), multiplyThenDivide64Bit(sa64, sb64, sc64));

    // 64 bit signed clamp to maximum, passing through saturatin_cast.
    sa64 = 0x7FFFFFFFFFFFFFFFLL, sb64 = 4, sc64 = 2;
    EXPECT_EQ(porting::numeric_limits<int64_t>::max(), saturating_cast<int64_t>(multiplyThenDivide64Bit(sa64, sb64, sc64)));

    // 64 bit signed result clamped to signed minimum.
    sa64 = -1 * 0x4000000000000000LL, sb64 = 4, sc64 = 2;
    EXPECT_EQ(porting::numeric_limits<int64_t>::min(), multiplyThenDivide64Bit(sa64, sb64, sc64));

    // 64 bit result, negative, 'might overflow' case - not clamping
    sa64 = -1 * 0x4000000000000000LL, sb64 = 2, sc64 = 4;
    EXPECT_EQ(-1 * 0x2000000000000000LL, multiplyThenDivide64Bit(sa64, sb64, sc64));

    // 64 bit result, negative, 'might overflow' case. 'might overflow', swapped, - not clamping
    sa64 = 2, sb64 = -1 * 0x4000000000000000LL, sc64 = 4;
    EXPECT_EQ(-1 * 0x2000000000000000LL, multiplyThenDivide64Bit(sa64, sb64, sc64));

    // 64 bit signed clamping to unsigned minimum, saturating_cast<uint64_t> cannot be used.
    ua64 = 0x7FFFFFFFFFFFFFFFLL, sb64 = -4, sc64 = 2;
    EXPECT_EQ(porting::numeric_limits<uint64_t>::min(), multiplyThenDivide64Bit(ua64, sb64, sc64));

    // 64 bit unsigned clamping to unsigned 64 bit max.
    ua64 = 0x7FFFFFFFFFFFFFFFLL, ub64 = 10, uc64 = 2;
    EXPECT_EQ(porting::numeric_limits<uint64_t>::max(), multiplyThenDivide64Bit(ua64, ub64, uc64));

    // 64 bit result - 'might overflow' case. Loss of precision due to division - not clamping
    ua64 = 0x7FFFFFFFFFFFFFFFLL, ub64 = 5, uc64 = 10;
    EXPECT_EQ(static_cast<uint64_t>(0x3ffffffffffffffcLL), multiplyThenDivide64Bit(ua64, ub64, uc64));

    // 64 bit result - 'might overflow' case. Loss of precision due to division - swap numerators - not clamping
    ua64 = 20U, ub64 = 0x3FFFFFFFFFFFFFFFLL, uc64 = 40;
    EXPECT_EQ(static_cast<uint64_t>(0x1FFFFFFFFFFFFFF4LL), multiplyThenDivide64Bit(ua64, ub64, uc64));

    // 64 bit clamping in 'might overflow' case - unsigned. clamp to max.
    EXPECT_EQ(porting::numeric_limits<uint64_t>::max(), multiplyThenDivide64Bit(7ULL, 0xFFFFFFFFFFFFFFFFULL, 5ULL));

    // 64 bit clamping in 'might overflow' case - unsigned. clamp to zero
    EXPECT_EQ(porting::numeric_limits<uint64_t>::min(), multiplyThenDivide64Bit(0xFFFFFFFFFFFFFFFFULL, -7LL, 5ULL));
    EXPECT_EQ(porting::numeric_limits<uint64_t>::min(), multiplyThenDivide64Bit(0xFFFFFFFFFFFFFFFFULL, 7ULL, -5LL));

    // 64 bit clamping in 'might overflow' case - unsigned, positive limit
    EXPECT_EQ(porting::numeric_limits<int64_t>::max(), multiplyThenDivide64Bit(7LL, 0x7FFFFFFFFFFFFFFFLL, 5LL));

    // 64 bit clamping in 'might overflow' case - unsigned, negative extent
    EXPECT_EQ(porting::numeric_limits<int64_t>::min(), multiplyThenDivide64Bit(-7LL, 0x7FFFFFFFFFFFFFFFLL, 5LL));

    // 64 bit clamping in 'might overflow' case - unsigned -- FAILS.
    // ua64 = 0xFFFFFFFFFFFFFFFFLL, sb64 = -7, sc64 = -5;
    // EXPECT_EQ(porting::numeric_limits<uint64_t>::max(), multiplyThenDivide64Bit(ua64, sb64, sc64));
}

TEST_F(BandwidthPolicyTest, checkEstimatedDownloadTime) {
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._bitrateBps = subchan._bitrate * 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);
    m_myPolicy.setSubchannelBitrates(available, false);

    {
        //Default state is initialised with 2s segment duration, no early timeout
        EXPECT_EQ( 500, getCurrentEstimatedDLTimeMs(m_myPolicy, 4000000));
        //Specifying zero bitrate mustn't crash and will return assuming 1b/s
        EXPECT_EQ( 2000000000, getCurrentEstimatedDLTimeMs(m_myPolicy, 0));
        //Modifying the estimated segment duration to be very large and specifying zero bitrate should be capped to the largest positive value
        m_myPolicy.setEstimatedSegmentDuration(DurationMs(1)<<((sizeof(DurationMs)*8) - 5));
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
            porting::string br(Label::fromBitrate(available.front()));
            m_myPolicy.setContentBitrate(br, x * 1000000);
        }
        EXPECT_EQ( 4000, getCurrentEstimatedDLTimeMs(m_myPolicy, 1500000));
    }

}

TEST_F(BandwidthPolicyTest, checkObservedTransferRateAverage) {
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._bitrateBps = subchan._bitrate * 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);
    m_myPolicy.setSubchannelBitrates(available, false);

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
        virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {}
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
    m_myPolicy.removeSubchannel(Label::fromBitrate(100000UL));
    // Initial tune returns the lowest. After removing the previous lowest, this should return what was originally the second lowest.
    EXPECT_EQ(200000, Label::getBitrate(m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime).getLabelledBitrate()));
}

typedef BandwidthPolicyTestWithPreflightOptions<1000, 0, 20000> test1Tune0bound2segBuffer;
TEST_F(test1Tune0bound2segBuffer, testHighBandwidth) {
    //BR's are 100, 200, 500, 1000, 1500, 2000
    SegmentCount sc(1, 10, 10);

    m_myPolicy.setEstimatedSegmentDuration(10000);
    m_myPolicy.setObservedTransferRate(11000000, 1, 0);

    // need to fetch 2 segments (20s) in 1 second, with a bitrate of 11mbps.
    DurationMs interReqTimeMs = 0;
    SubChannel channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/500000", channel.getLabelledBitrate());

    m_myPolicy.setBufferDurationMs(10000);
    m_myPolicy.beginNextSegment();

    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/500000", channel.getLabelledBitrate());
}

TEST_F(test1Tune0bound2segBuffer, testLowBandwidth) {
    //BR's are 100, 200, 500, 1000, 1500, 2000
    SegmentCount sc(1, 10, 10);

    m_myPolicy.setSegmentDurationMs(10000, false);
    m_myPolicy.setObservedTransferRate(1000000, 1, 0);

    // need to fetch 2 segments (20s) in 1 second, with a bitrate of 11mbps.
    DurationMs interReqTimeMs = 0;
    SubChannel channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/100000", channel.getLabelledBitrate());

    m_myPolicy.setBufferDurationMs(10000);
    m_myPolicy.beginNextSegment();

    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/100000", channel.getLabelledBitrate());
}

typedef BandwidthPolicyTestWithPreflightOptions<1000, 400000, 20000> test1Tune400kbound2segBuffer;
TEST_F(test1Tune400kbound2segBuffer, testLowBandwidth) {
    //BR's are 100, 200, 500, 1000, 1500, 2000
    SegmentCount sc(1, 10, 10);

    m_myPolicy.setEstimatedSegmentDuration(10000);
    m_myPolicy.setObservedTransferRate(1000000, 1, 0);

    // need to fetch 2 segments (20s) in 1 second, with a bitrate of 11mbps.
    DurationMs interReqTimeMs = 0;
    SubChannel channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/500000", channel.getLabelledBitrate());

    m_myPolicy.setBufferDurationMs(10000);
    m_myPolicy.beginNextSegment();

    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/500000", channel.getLabelledBitrate());
}

typedef BandwidthPolicyTestWithPreflightOptions<5000, 0, 20000> test5Tune0bound2segBuffer;
TEST_F(test5Tune0bound2segBuffer, testHighBandwidth) {
    //BR's are 100, 200, 500, 1000, 1500, 2000
    SegmentCount sc(1, 10, 10);

    m_myPolicy.setSegmentDurationMs(10000, false);
    m_myPolicy.setObservedTransferRate(11000000, 1, 0);

    // need to fetch 2 segments (20s) in 1 second, with a bitrate of 11mbps.
    DurationMs interReqTimeMs = 0;
    SubChannel channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/2000000", channel.getLabelledBitrate());

    m_myPolicy.setBufferDurationMs(10000);
    m_myPolicy.beginNextSegment();

    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/2000000", channel.getLabelledBitrate());
}


TEST_F(BandwidthPolicyTest, checkRemoveLastBandwidth){
    ABR_SUBCHANNEL_DETAIL subchan;
    memset(&subchan, 0, sizeof(subchan));
    subchan._bitrate = 1000;
    subchan._bitrateBps = subchan._bitrate * 1000;
    subchan._canBeSelected = 1;
    porting::vector<ABR_SUBCHANNEL_DETAIL> available = porting::list_of<ABR_SUBCHANNEL_DETAIL>(subchan);

    m_myPolicy.setSubchannelBitrates(available, false);

    m_myPolicy.removeSubchannel(Label::fromBitrate(subchan._bitrateBps));
    // there should be no more valid subchannels left
    EXPECT_FALSE(m_myPolicy.onValidSubchannel());

}

TEST_F(BandwidthPolicyTest, getOptimumHighWithBuffer) {
    setObservedRate();
    m_myPolicy.setBufferDurationMs(4000);
    getOptimumSubchannel(m_myPolicy, 4000, 2000000);
    // picks highest bandwidth
    EXPECT_TRUE(isHighestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumHighWithLowBuffer) {
    setObservedRate();
    m_myPolicy.setBufferDurationMs(1000);
    getOptimumSubchannel(m_myPolicy, 4000, 2000000);
    // should pick mid-level bandwidth as higher rates will trigger immediate timeout
    EXPECT_FALSE(isHighestBitrate(m_myPolicy));
    EXPECT_FALSE(isLowestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumHighWithoutBuffer) {
    setObservedRate();
    m_myPolicy.setBufferDurationMs(0);
    getOptimumSubchannel(m_myPolicy, 4000, 2000000);
    // Behaviour has changed due to introduction of underflow handing (moves back to preflight).
    // Given the high BR, the lowest subchannel is not required.
    EXPECT_FALSE(isLowestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumLowWithBuffer) {
    setObservedRate();
    m_myPolicy.setBufferDurationMs(4000);
    getOptimumSubchannel(m_myPolicy, 1000, 900);
    EXPECT_TRUE(isLowestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumLowWithoutBuffer) {
    setObservedRate();
    m_myPolicy.setBufferDurationMs(0);
    getOptimumSubchannel(m_myPolicy, 1000, 900);
    EXPECT_TRUE(isLowestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, getOptimumNegative) {
    setObservedRate();
    getOptimumSubchannel(m_myPolicy, -5000, 1000000);
    EXPECT_TRUE(isLowestBitrate(m_myPolicy));
}

TEST_F(BandwidthPolicyTest, forcingKnownSegmentDurationStopsThisLoop ) {
    porting::list<unsigned long> bitrates = porting::list_of<unsigned long>(200)(450)(750)(1200)(1800);
    m_myPolicy.setIsUnpaced(true);
    porting::vector<ABR_SUBCHANNEL_DETAIL> available;
    for(porting::list<unsigned long>::const_iterator iter = bitrates.begin();
        iter != bitrates.end(); ++iter) {

        ABR_SUBCHANNEL_DETAIL subchan;
        subchan._bitrate = *iter;
        subchan._bitrateBps = subchan._bitrate * 1000;
        subchan._canBeSelected = 1;
        subchan._horizontalRes = 704;
        subchan._verticalRes = 576;
        available.push_back(subchan);

    }

    m_myPolicy.setSubchannelBitrates(available, false);

    {
        //Fill up history with observed rates from log
        porting::list<unsigned long> transferRates = porting::list_of<unsigned long>
            (1893633)(352726)(352483)(932209)(3403718)
            (3393383)(3131858)(3129557)(383951)(995852)
            (995852)(2062647)(1118603)(971865)(971755);

        m_myPolicy.setEstimatedSegmentDuration(10000);

        for(porting::list<unsigned long>::const_iterator iter = transferRates.begin();
            iter != transferRates.end(); ++iter) {
            m_myPolicy.setObservedTransferRate(*iter, 1000, 0);
        }

        m_myPolicy.setBufferDurationMs(19703);

        SegmentCount counter(320509, 0, 320519);
        DurationMs targetRequestTime = 0;
        SubChannel subchannel = m_myPolicy.getSubchannel(false, counter, targetRequestTime);
        m_myPolicy.beginNextSegment();
        subchannel = m_myPolicy.getSubchannel(false, counter, targetRequestTime);
        m_myPolicy.beginNextSegment();
        subchannel = m_myPolicy.getSubchannel(false, counter, targetRequestTime);
        m_myPolicy.beginNextSegment();

        EXPECT_EQ(750000, subchannel.getLabelledBitrateAsbps());
        // segment is shorter than expected, without forcing known duration bandwidth policy estimates it is on 6.1 seconds long instead of 10 seconds
        m_myPolicy.setSegmentDurationMs(10000, true);

        // initialise delivery clock to avoid buffer cushion
        m_dc.initialiseDeliveryTime(iso13818_1::PCR().fromMilliseconds(0), iso13818_1::PCR().fromMilliseconds(0));

        m_myPolicy.setBufferDurationMs(17242);
        bool shouldTimeout = m_myPolicy.isTimeoutRequired(238178, 2330, 572836, 17242, counter);
        EXPECT_FALSE(shouldTimeout);
    }

}

TEST_F(test5Tune0bound2segBuffer, testbandwidthduringtrickmode) {
    //BR's are 100, 200, 500, 1000, 1500, 2000
    SegmentCount sc(1, 10, 10);
    m_myPolicy.setSegmentDurationMs(10000, false);
    m_myPolicy.setObservedTransferRate(11000000, 1, 0);

    // need to fetch 2 segments (20s) in 1 second, with a bitrate of 11mbps.
    DurationMs interReqTimeMs = 0;
    SubChannel channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/2000000", channel.getLabelledBitrate());

    // change the mode to Trickmode and expect the lowest bitrate during trick mode.
    m_myPolicy.setExpectedRequests(3,ABR_TRICK_MODE_TYPE_IFRAME);
    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/100000", channel.getLabelledBitrate());

    m_myPolicy.setBufferDurationMs(0);
    m_myPolicy.beginNextSegment();

    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/100000", channel.getLabelledBitrate());

    m_myPolicy.setBufferDurationMs(0);
    m_myPolicy.beginNextSegment();

    channel = m_myPolicy.getSubchannel(false, sc, interReqTimeMs);
    EXPECT_EQ("Bitrate/100000", channel.getLabelledBitrate());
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



struct maxTferRate : bitrateExpectation {
    maxTferRate(DurationMs segDur = 2000) : bitrateExpectation(6000, 2500000, 2000000, -1, segDur)
    {
    }
};

struct minTferRate : bitrateExpectation {
    minTferRate(DurationMs segDur = 2000) : bitrateExpectation(5000, 125000, 100000, -1, segDur)
    {
    }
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
        m_bitrateExpectations[1].m_bufferDuration = 2000;   // rate is 125k, rep is 100k, buffer will increase 400ms each segment
        m_bitrateExpectations[3].m_bufferDuration = 2400;
        m_bitrateExpectations[4].m_bufferDuration = 2800;
        m_bitrateExpectations[5].m_bufferDuration = 3200;
        m_bitrateExpectations[6].m_bufferDuration = 3400;
        m_bitrateExpectations[7].m_bufferDuration = 3800;
        m_bitrateExpectations[8].m_bufferDuration = 4200;
        m_bitrateExpectations[9].m_bufferDuration = 4600;

    }
};

struct bitrateDropTest : bitrateTest {
    bitrateDropTest()
    {
        // Start off with a few transfers at the max rate
        m_bitrateExpectations = porting::vector<bitrateExpectation>(2, maxTferRate());
        // Irrelevant to what the test is checking, and easier if it starts with a tune time.
        m_bitrateExpectations[0].m_expectedBandwidth = 2000000;
        // A Transfer just below the chosen bitrate should not cause a drop in selected bandwidth so long as
        // there is sufficient data in the buffer.
        bitrateExpectation brExpectation(5000, 1950000, 2000000, -1);
        m_bitrateExpectations.push_back(brExpectation);
        // Pump the average back up a bit
        for (int i = 0; i < 5; i++ ) {
            m_bitrateExpectations.push_back(maxTferRate());
        }
        // Now a transfer below the max rate to nudge the decision to go 1 bitrate lower - it should then stay there.
        brExpectation.m_transferRate = 1600000;
        m_bitrateExpectations.push_back(brExpectation);
        brExpectation.m_expectedBandwidth = 1500000;
        // Make sure the buffer is not large enough to allow a jump back up to 2000000;
        brExpectation.m_bufferDuration = 4200;
        for (int i = 0; i < 4; i++ ) {
            m_bitrateExpectations.push_back(brExpectation);
        }

        // To reviewer: I'll remove this comment before committing. No idea where 1.8 was coming from, we've just done 5 transfers i.e. 20 updates
        // of 1.6mbps, so that is obviously the current average.

        // Now reduce the amount of data buffered to trigger another drop in bitrate
        // a 1.5 Mbps 2 sec segment at 1.6 Mbps would take 1875 ms to transfer, since we try to maintain 1 segment (2000ms) in the buffer
        // reduce the buffer time to 3700 and the rate should drop again.
        brExpectation.m_bufferDuration = 3700;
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
        bitrateExpectation brExpectation(2000, 190000, 100000, -1);
        m_bitrateExpectations.push_back(brExpectation);

        brExpectation.m_bufferDuration = 3500;
        brExpectation.m_expectedBandwidth = 100000;
        m_bitrateExpectations.push_back(brExpectation);

        // once into normal playback we can probe up
        brExpectation.m_bufferDuration = 5000;
        brExpectation.m_expectedBandwidth = 200000;
        m_bitrateExpectations.push_back(brExpectation);


        // Now whack up the bitrate and go to a higher bitrate.
        brExpectation.m_transferRate = 400000;
        brExpectation.m_expectedBandwidth = 500000;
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
        // not sure where the previous numbers came from. actually only got 1250000
        bitrateExpectation brExpectation(6000, 3500000, 1000000, -1);
        brExpectation.m_timeoutReason = BandwidthPolicy::TIMEOUT_NONE;
        m_bitrateExpectations.push_back(brExpectation);

        brExpectation.m_expectedBandwidth = 2000000;
        brExpectation.m_expectTimeout = -1;
        brExpectation.m_timeoutReason = BandwidthPolicy::TIMEOUT_NONE;
        m_bitrateExpectations.push_back(brExpectation);

        // Next we will lower the bitrate and the buffer level to trigger a timeout part way through the transfer
        // After the first 1/3 we will have transferred 0 bytes in 1111 ms, which leaves about 380 ms to do the
        // rest of the transfer, so we bomb down to the lowest bitrate.
        brExpectation.m_transferRate = 666666;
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
        this->m_myPolicy.setObservedTransferRate(it->m_transferRate, 10, NULL, 0, true);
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
        //hack to make the dodgy test work! once the download is done, we want the buffer to reflect it!
        porting::vector<bitrateExpectation>::iterator tmpIter = it;
        ++tmpIter;
        if (tmpIter != theTest.m_bitrateExpectations.end()) {
            this->m_myPolicy.setBufferDurationMs(tmpIter->m_bufferDuration);
        }
        this->m_myPolicy.beginNextSegment();
    }
}

TEST_F(BandwidthPolicyTest, serializeTest){
    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.setEstimatedSegmentDuration(2000);

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));

    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000);
    }
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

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
    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));
    m_myPolicy.beginNextSegment();
    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());
    EXPECT_EQ(0,m_myPolicy.restoreSessionStatus(buff,&length));
    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));
    EXPECT_EQ(2000000, result.getLabelledBitrateAsbps());

    delete []buff;
}

/**
 * After restoring, first chunk downloads at much slower rate, so second chunk is after channel change deadline
 */
TEST_F(BandwidthPolicyTest, serializeTestSlowNetwork){
    m_myPolicy.setBufferDurationMs(6000, 0);
    m_myPolicy.setEstimatedSegmentDuration(2000);

    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));

    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    m_myPolicy.setObservedTransferRate(99999999, 1, 0);
    for (int i = 0 ; i<10; ++i) {
        m_myPolicy.setObservedChunkDurationMs(2000);
    }
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    EXPECT_EQ(ABR_SELECTION_STATE_TRANSITION, getState(m_myPolicy));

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
    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy));
    // first chunk takes too long, remaining requests will stay on the lowest bitrate
    m_sc.m_now += 8500;
    // if time has moved on 8.5s, the buffer will have emptied, there was only 6s in it... Broken test, but will make it as accurate as possible
    m_myPolicy.setBufferDurationMs(0, 0);
    m_myPolicy.notifyUnderflow();
    m_myPolicy.beginNextSegment();
    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());
    EXPECT_EQ(0,m_myPolicy.restoreSessionStatus(buff,&length));
    result = m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    EXPECT_EQ(ABR_SELECTION_STATE_PRE_FLIGHT, getState(m_myPolicy)); // PRE FLIGHT still due to underflow
    EXPECT_EQ(100000, result.getLabelledBitrateAsbps());

    // underflow shouldn't trigger a timeout in VOD, but will in live
    m_myPolicy.setIsLive(true);
    m_myPolicy.setBufferDurationMs(0, 0);
    // elapsed time will be equal to total timeout
    EXPECT_TRUE(m_myPolicy.isTimeoutRequired(100, 1000, 500000, 1000, SegmentCount(1, 10, 10)));

    // should be the same for vod
    m_myPolicy.setIsLive(false);
    m_myPolicy.setBufferDurationMs(0, 0);
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(100, 1000, 500000, 1000, SegmentCount(1, 10, 10)));

    delete []buff;
}

// This test covers CQ1580948. When Restoring session just before
// change to CHANNEL_CHANGE_SUBSEQUENT_CHUNKS state, the bitrate
// should not drop to the lowest available.
TEST_F(BandwidthPolicyTest, RestoreJustBeforeChangeToSubsequentStateShouldNotDropRate){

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

    // channel change
    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    // Bitrate should not drop to lowest
    EXPECT_FALSE(m_myPolicy.isLowestBitrate());

    m_myPolicy.getSubchannel(false, m_cc, m_interRequestTime);
    m_myPolicy.beginNextSegment();

    m_myPolicy.getSubchannel(true, m_cc, m_interRequestTime);
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(100, 1000, 500000, 500, SegmentCount(1, 10, 10)));

    delete []buff;
}

TEST_F(BandwidthPolicyTest, testBitrateSorting) {

    porting::list<unsigned long> bitrates;
    bitrates.push_back(500);
    bitrates.push_back(1000);
    bitrates.push_back(200);
    bitrates.push_back(1500);
    bitrates.push_back(2000);
    bitrates.push_back(100);

    porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels;
    for(porting::list<unsigned long>::const_iterator iter = bitrates.begin();
        iter != bitrates.end(); ++iter) {

        ABR_SUBCHANNEL_DETAIL subchan;
        subchan._bitrate = *iter;
        subchan._bitrateBps = subchan._bitrate * 1000;
        subchan._canBeSelected = 1;
        subchan._horizontalRes = 704;
        subchan._verticalRes = 576;
        subchannels.push_back(subchan);
    }

    m_myPolicy.setSubchannelBitrates(subchannels, false);

    EXPECT_EQ(100000, getCurrentSubchannel(m_myPolicy)->getLabelledBitrateAsbps());
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

    EXPECT_EQ(200000, getCurrentSubchannel(m_myPolicy)->getLabelledBitrateAsbps());
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

    EXPECT_EQ(500000, getCurrentSubchannel(m_myPolicy)->getLabelledBitrateAsbps());
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

    EXPECT_EQ(1000000, getCurrentSubchannel(m_myPolicy)->getLabelledBitrateAsbps());
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

    EXPECT_EQ(1500000, getCurrentSubchannel(m_myPolicy)->getLabelledBitrateAsbps());
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

    EXPECT_EQ(2000000, getCurrentSubchannel(m_myPolicy)->getLabelledBitrateAsbps());
    m_myPolicy.removeSubchannel(getCurrentSubchannel(m_myPolicy)->getLabelledBitrate());

}

/*
Test ensures we dont time out in vod on the lowest subchannel. The following scenarios are covered:
i) Initial tune logic

ii) Normal playback in differing states
    healthy bitrate:
        with high buffer
        with low buffer
        with zero buffer
    low bitrate:
        with high buffer
        with low buffer
        with zero buffer
*/

TEST_F(BandwidthPolicyTest, neverTimeoutOnLowestSubchannelInVod) {
    SegmentCount sc(1, 10, 10);

    // Test initial tune state
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

    // Move to normal playback state for rest of tests
    for (int i = 0; i < 3; ++i) {
        m_myPolicy.beginNextSegment();
    }

    m_myPolicy.dropToLowest();
    m_myPolicy.setObservedTransferRate(100000000, 10000, 0);
    m_myPolicy.setBufferDurationMs(50000);
    m_myPolicy.setIsLive(false);

    // Test with healthy buffer and bitrate
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

    // Test with low buffer and healthy bitrate
    m_myPolicy.setBufferDurationMs(2000);

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

    // Test with zero buffer and healthy bitrate
    m_myPolicy.setBufferDurationMs(0);

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

    // test with healthy buffer but low bitrate
    m_myPolicy.setObservedTransferRate(10000, 10000, 0);
    m_myPolicy.setObservedTransferRate(10000, 10000, 0);
    m_myPolicy.setObservedTransferRate(10000, 10000, 0);

    m_myPolicy.setBufferDurationMs(50000);

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

    // test with low buffer and low bitrate
    m_myPolicy.setBufferDurationMs(2000);

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

    // test with zero buffer and low bitrate
    m_myPolicy.setBufferDurationMs(0);

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 5000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 5000, 100000, 100000, sc));

    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(90000, 8000, 100000, 100000, sc));
    EXPECT_FALSE(m_myPolicy.isTimeoutRequired(5, 8000, 100000, 100000, sc));

}

// 9 defined tests with varying configs, designed for a 5s segment asset.
// Whilst it looks like we're only testing tune, it's the same logic, you just plug in different values so the test is effective for all
typedef BandwidthPolicyTestWithPreflightOptions<0, 0, 5000> test0sTarget1SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<0, 0, 10000> test0sTarget2SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<0, 0, 15000> test0sTarget3SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<1000, 0, 5000> test1sTarget1SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<1000, 0, 10000> test1sTarget2SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<1000, 0, 15000> test1sTarget3SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<5000, 0, 5000> test5sTarget1SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<5000, 0, 10000> test5sTarget2SegBuffered;
typedef BandwidthPolicyTestWithPreflightOptions<5000, 0, 15000> test5sTarget3SegBuffered;


/*
  Hopefully the below structure will be readable enough.  The name describes the scenario being tested
  i.e. 1sTarget2SegBufferedExpectations is a container of the expectations when we configure startup for 1 second target tune time, and 2 segments buffered before rendering starts.

  Each expectations container contains 6 expectations.  When a bandwidth history is present, CC logic takes 5 segments, and we also want to test the first segment in normal playback
  Each container will have (in this order): - A high Bandwidth scenario
                                            - A low bandwidth scenario
                                            - A mid range bandwidth scenario
                                            - A sudden increase bandwidth scenario (3 segs low, 3 segs high)
                                            - A sudden decrease bandwidth scenario (3 segs high, 3 segs low)
*/

struct highBitrate : bitrateTest {
    highBitrate() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(6, maxTferRate(5000));
        m_bitrateExpectations[0].m_bufferDuration = 0;
        m_bitrateExpectations[1].m_bufferDuration = 5000;
    }

} _high;

struct lowBitrate : bitrateTest {
    lowBitrate() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(6, minTferRate(5000));
        m_bitrateExpectations[0].m_bufferDuration = 0;
        m_bitrateExpectations[1].m_bufferDuration = 5000;
    }

} _low;

struct midrange : bitrateTest {
    midrange() {
        for (int i = 0; i < 6; ++i) {
            m_bitrateExpectations.push_back(bitrateExpectation(0, 1800000, 1500000, -1, 5000));
        }
        m_bitrateExpectations[1].m_bufferDuration = 5000;
    }

} _mid;

struct bitrateIncreasing : bitrateTest {
    bitrateIncreasing() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(3, minTferRate(5000));
        m_bitrateExpectations.push_back(bitrateExpectation(0, 2500000, 2000000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(0, 2500000, 2000000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(0, 2500000, 2000000, -1, 5000));
        m_bitrateExpectations[0].m_bufferDuration = 0;
        m_bitrateExpectations[1].m_bufferDuration = 5000;
    }

} _inc;

struct bitrateDecreasing : bitrateTest {
    bitrateDecreasing() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(3, maxTferRate(5000));
        m_bitrateExpectations.push_back(bitrateExpectation(0, 500000, 1000000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(0, 500000, 500000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(0, 500000, 500000, -1, 5000));
        m_bitrateExpectations[0].m_bufferDuration = 0;
        m_bitrateExpectations[1].m_bufferDuration = 5000;
    }
} _dec;


/**
 * Epectations for 0 second target tune time and 1 segment for min buffer before delivery
 */

// quick start on high bitrate = start low, work way up
struct Expect0s1SegHighBR : highBitrate {
    Expect0s1SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[2].m_bufferDuration = 7000;
        m_bitrateExpectations[3].m_bufferDuration = 8000;
        m_bitrateExpectations[4].m_bufferDuration = 9000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;

    }
} _0s1SegHighBR;

// low bitrate, small buffer + quick start = always on low
struct Expect0s1SegLowBR : lowBitrate {
    Expect0s1SegLowBR() {
         // first seg in the buffer
        m_bitrateExpectations[2].m_bufferDuration = 6000;
        m_bitrateExpectations[3].m_bufferDuration = 7000;
        m_bitrateExpectations[4].m_bufferDuration = 8000;
        m_bitrateExpectations[5].m_bufferDuration = 9000;
    }
} _0s1SegLowBR;

// quick start on mid range = start low, work way up slowly
struct Expect0s1SegMidBR : midrange {
    Expect0s1SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[2].m_bufferDuration = 7223;
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[3].m_bufferDuration = 8057;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        /* From segemnts 1-4 (inclusive) we're in the transition state and trying to build up 1 extra segment in the buffer.
           Since we are trying to do this over 4 segments, we aim to increase the buffer by 1250ms per download, i.e. 3750ms per download on average.
           At 1.8Mbps, the 1.5mbps rep takes 4166ms to fetch (just too long) and the 1mbps rep takes 2777 (much quicker than required) which is why
           we end up going between them. (1+4 on 1, 2+3 on 1.5 to be precise).
        */
        m_bitrateExpectations[4].m_bufferDuration = 8891;
        m_bitrateExpectations[4].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[5].m_bufferDuration = 11114;
        m_bitrateExpectations[5].m_expectedBandwidth= 2000000;
    };
} _0s1SegMidBR;

// quick start with sudden increase = start low and jump up
struct Expect0s1SegIncBR : bitrateIncreasing {
    Expect0s1SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 6000;
        m_bitrateExpectations[3].m_bufferDuration = 7000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // on this DL go from 125k ->2.5M
        m_bitrateExpectations[4].m_bufferDuration = 11800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // 2 rung jump
        m_bitrateExpectations[5].m_bufferDuration = 15800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // another 2 rung jump

    }
} _0s1SegIncBR;

// quick start with sudden decrease = start low, work way up, timeout, drop to appropriate level.
struct Expect0s1SegDecBR : bitrateDecreasing {
    Expect0s1SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[2].m_bufferDuration = 7000;
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_bufferDuration = 8000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 7000; // gone down as last seg was cancelled
        m_bitrateExpectations[4].m_expectedBandwidth = 200000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;
    }
} _0s1SegDecBR;



const bitrateTest* test0sTarget1SegBufferedExpectations[] = { &_0s1SegHighBR, &_0s1SegLowBR, &_0s1SegMidBR, &_0s1SegIncBR, &_0s1SegDecBR};
INSTANTIATE_TEST_CASE_P(preflight, test0sTarget1SegBuffered, testing::ValuesIn(test0sTarget1SegBufferedExpectations));



/**
 * Epectations for 0 second target tune time and 2 segment for min buffer before delivery
 */

// buffer 2 as quickly as possible then work way up
struct Expect0s2SegHighBR : highBitrate {
    Expect0s2SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000; // 2 full segs buffered before starting
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000; // this means we can go straight to 2mbps
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[4].m_bufferDuration = 12000;
        m_bitrateExpectations[5].m_bufferDuration = 13000;
    }

} _0s2SegHighBR;

// buffer 2 then stay on lowest due to low bandwidth
struct Expect0s2SegLowBR : lowBitrate{
    Expect0s2SegLowBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[4].m_bufferDuration = 12000;
        m_bitrateExpectations[5].m_bufferDuration = 13000;
        m_bitrateExpectations[5].m_expectedBandwidth = 200000;
    }
} _0s2SegLowBR;


// buffer 2, mid range bandwidth = slowly work way up
struct Expect0s2SegMidBR : midrange {
    Expect0s2SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000; // 2 full segs buffered before starting
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000; // this means we can go straight to most appropriate bitrate
        m_bitrateExpectations[3].m_bufferDuration = 10834;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[4].m_bufferDuration = 11668;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 12502;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    }

}_0s2SegMidBR;

struct Expect0s2SegIncBR : bitrateIncreasing {
    Expect0s2SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // bitrate increases during this segment 125k ->2.5mbps
        m_bitrateExpectations[4].m_bufferDuration = 15800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // 2 rung jump
        m_bitrateExpectations[5].m_bufferDuration = 19800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // 2 rung jump

    }
} _0s2SegIncBR;

struct Expect0s2SegDecBR : bitrateDecreasing {
    Expect0s2SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000;
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 10000; // gone down as last seg was cancelled
        m_bitrateExpectations[4].m_expectedBandwidth = 500000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;
    }
} _0s2SegDecBR;


const bitrateTest* test0sTarget2SegBufferedExpectations[] = { &_0s2SegHighBR, &_0s2SegLowBR, &_0s2SegMidBR, &_0s2SegIncBR, &_0s2SegDecBR };
INSTANTIATE_TEST_CASE_P(preflight, test0sTarget2SegBuffered, testing::ValuesIn(test0sTarget2SegBufferedExpectations));

/**
 * Expectations for 0 second tune time and 3 segments buffered before delivery
 */


// buffer 3 as quickly as possible then work way up
struct Expect0s3SegHighBR : highBitrate {
    Expect0s3SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;  // 3 full segs buffered before starting
        m_bitrateExpectations[4].m_bufferDuration = 16000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
    }

} _0s3SegHighBR;

// buffer 2 then stay on lowest due to low bandwidth
struct Expect0s3SegLowBR : lowBitrate {
    Expect0s3SegLowBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[4].m_bufferDuration = 16000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
    }
} _0s3SegLowBR;


// buffer 2, mid range bandwidth = slowly work way up
struct Expect0s3SegMidBR : midrange {
    Expect0s3SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000; // 3 full segs buffered before starting
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;// this means we can go straight to most appropriate bitrate
        m_bitrateExpectations[4].m_bufferDuration = 15834;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 16668;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    }

}_0s3SegMidBR;

struct Expect0s3SegIncBR : bitrateIncreasing {
    Expect0s3SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // bitrate increases during this segment 125k ->2.5mbps
        m_bitrateExpectations[4].m_bufferDuration = 19800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // average reaches 360k
        m_bitrateExpectations[5].m_bufferDuration = 23800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // average reaches

    }
} _0s3SegIncBR;

struct Expect0s3SegDecBR : bitrateDecreasing {
    Expect0s3SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000;
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 14000;
        // Just because the below looks strange:  We are configured for 3segs/15secs in the buffer. 14s in the buffer, 500kbps bandwidth.
        // We dont want to drop below 10s (so we go back to the target buffer level after download, i.e. 4s to fetch a segment. Thus
        // the 500kbps representation is just too high, so get one at 200k before going back to the 500kbps subchannel.
        m_bitrateExpectations[4].m_expectedBandwidth = 200000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
        m_bitrateExpectations[5].m_expectedBandwidth = 500000;

    }
} _0s3SegDecBR;

const bitrateTest* test0sTarget3SegBufferedExpectations[] = { &_0s3SegHighBR, &_0s3SegLowBR, &_0s3SegMidBR, &_0s3SegIncBR, &_0s3SegDecBR };
INSTANTIATE_TEST_CASE_P(preflight, test0sTarget3SegBuffered, testing::ValuesIn(test0sTarget3SegBufferedExpectations));

/**
 * Expectations for 1 second tune time and 1 segments buffered before delivery
 */

  // quick start on high bitrate = start low, work way up
struct Expect1s1SegHighBR : highBitrate {
    Expect1s1SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[2].m_bufferDuration = 7000;
        m_bitrateExpectations[3].m_bufferDuration = 8000;
        m_bitrateExpectations[4].m_bufferDuration = 9000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;

    }
} _1s1SegHighBR;

// low bitrate, small buffer + quick start = always on low
struct Expect1s1SegLowBR : lowBitrate {
    Expect1s1SegLowBR() {
        // first seg in the buffer
        m_bitrateExpectations[2].m_bufferDuration = 6000;
        m_bitrateExpectations[3].m_bufferDuration = 7000;
        m_bitrateExpectations[4].m_bufferDuration = 8000;
        m_bitrateExpectations[5].m_bufferDuration = 9000;
    }
} _1s1SegLowBR;

// quick start on mid range = start low, work way up slowly
struct Expect1s1SegMidBR : midrange {
    Expect1s1SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 200000; // one up from lowest since we now have a tune time
        m_bitrateExpectations[1].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[2].m_bufferDuration = 7223;
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[3].m_bufferDuration = 8057;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[4].m_bufferDuration = 8891;
        m_bitrateExpectations[4].m_expectedBandwidth = 1000000; // not loving the fact we have to drop down here then go up extra, but we're still in buffer fill
        m_bitrateExpectations[5].m_bufferDuration = 11114;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    };
} _1s1SegMidBR;

// quick start with sudden increase = start low and jump up
struct Expect1s1SegIncBR : bitrateIncreasing {
    Expect1s1SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 6000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 7000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // increase during this transfer
        m_bitrateExpectations[4].m_bufferDuration = 11800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // 2 rung jump
        m_bitrateExpectations[5].m_bufferDuration = 15800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // another 2 rung jump
    }
} _1s1SegIncBR;

// quick start with sudden decrease = start low, work way up, timeout, drop to appropriate level.
struct Expect1s1SegDecBR : bitrateDecreasing {
    Expect1s1SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[2].m_bufferDuration = 7000;
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_bufferDuration = 8000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 7000; // gone down as last seg was cancelled
        m_bitrateExpectations[4].m_expectedBandwidth = 200000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;
    }
} _1s1SegDecBR;


const bitrateTest* test1sTarget1SegBufferedExpectations[] = { &_1s1SegHighBR, &_1s1SegLowBR, &_1s1SegMidBR, &_1s1SegIncBR, &_1s1SegDecBR};
INSTANTIATE_TEST_CASE_P(preflight, test1sTarget1SegBuffered, testing::ValuesIn(test1sTarget1SegBufferedExpectations));


/**
 * Epectations for 1 second target tune time and 2 segment for min buffer before delivery
 */

  // buffer 2 as quickly as possible then work way up
struct Expect1s2SegHighBR : highBitrate {
    Expect1s2SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 200000;
        m_bitrateExpectations[1].m_expectedBandwidth = 200000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000; // 2 full segs buffered before starting
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000; // this means we can go straight to 2mbps
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[4].m_bufferDuration = 12000;
        m_bitrateExpectations[5].m_bufferDuration = 13000;
    }

} _1s2SegHighBR;

// buffer 2 then stay on lowest due to low bandwidth
struct Expect1s2SegLowBR : lowBitrate {
    Expect1s2SegLowBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[4].m_bufferDuration = 12000;
        m_bitrateExpectations[5].m_bufferDuration = 13000;
        m_bitrateExpectations[5].m_expectedBandwidth = 200000;
    }
} _1s2SegLowBR;


// buffer 2, mid range bandwidth = slowly work way up
struct Expect1s2SegMidBR : midrange {
    Expect1s2SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000; // 2 full segs buffered before starting
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000; // this means we can go straight to most appropriate bitrate
        m_bitrateExpectations[3].m_bufferDuration = 10834;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[4].m_bufferDuration = 11668;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 12502;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    }

}_1s2SegMidBR;

struct Expect1s2SegIncBR : bitrateIncreasing {
    Expect1s2SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // buffer level increases during this segment
        m_bitrateExpectations[4].m_bufferDuration = 15800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // two rung jump
        m_bitrateExpectations[5].m_bufferDuration = 19800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // another two rung jump

    }
} _1s2SegIncBR;

struct Expect1s2SegDecBR : bitrateDecreasing {
    Expect1s2SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 200000;
        m_bitrateExpectations[1].m_expectedBandwidth = 200000;
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 10000; // gone down as last seg was cancelled
        m_bitrateExpectations[4].m_expectedBandwidth = 500000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;
    }
} _1s2SegDecBR;


const bitrateTest* test1sTarget2SegBufferedExpectations[] = { &_1s2SegHighBR, &_1s2SegLowBR, &_1s2SegMidBR, &_1s2SegIncBR, &_1s2SegDecBR};
INSTANTIATE_TEST_CASE_P(preflight, test1sTarget2SegBuffered, testing::ValuesIn(test1sTarget2SegBufferedExpectations));

/**
 * Expectations for 1 second tune time and 3 segments buffered before delivery
 * Practically speaking, this is effectively the same behaviour as 0s3segs, but worth having the tests still as
 * different code paths are made when a non zero value is configured.
 */

 // buffer 3 within a second then work way up
struct Expect1s3SegHighBR : highBitrate {
    Expect1s3SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;  // 3 full segs buffered before starting
        m_bitrateExpectations[4].m_bufferDuration = 16000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
    }

} _1s3SegHighBR;

// buffer 2 then stay on lowest due to low bandwidth
struct Expect1s3SegLowBR : lowBitrate {
    Expect1s3SegLowBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[4].m_bufferDuration = 16000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
    }
} _1s3SegLowBR;


// buffer 2, mid range bandwidth = slowly work way up
struct Expect1s3SegMidBR : midrange {
    Expect1s3SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000; // 3 full segs buffered before starting
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;// this means we can go straight to most appropriate bitrate
        m_bitrateExpectations[4].m_bufferDuration = 15834;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 16668;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    }

}_1s3SegMidBR;

struct Expect1s3SegIncBR : bitrateIncreasing {
    Expect1s3SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // Bandwidth increases during this download
        m_bitrateExpectations[4].m_bufferDuration = 19800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000;
        m_bitrateExpectations[5].m_bufferDuration = 23800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;

    }
} _1s3SegIncBR;

struct Expect1s3SegDecBR : bitrateDecreasing {
    Expect1s3SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 100000;
        m_bitrateExpectations[1].m_expectedBandwidth = 100000;
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 14000;
        // Just because the below looks strange:  We are configured for 3segs/15secs in the buffer. 14s in the buffer, 500kbps bandwidth.
        // We dont want to drop below 10s (so we go back to the target buffer level after download, i.e. 4s to fetch a segment. Thus
        // the 500kbps representation is just too high, so get one at 200k before going back to the 500kbps subchannel.
        m_bitrateExpectations[4].m_expectedBandwidth = 200000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
        m_bitrateExpectations[5].m_expectedBandwidth = 500000;

    }
} _1s3SegDecBR;

const bitrateTest* test1sTarget3SegBufferedExpectations[] = { &_1s3SegHighBR, &_1s3SegLowBR, &_1s3SegMidBR, &_1s3SegIncBR, &_1s3SegDecBR };
INSTANTIATE_TEST_CASE_P(preflight, test1sTarget3SegBuffered, testing::ValuesIn(test1sTarget3SegBufferedExpectations));

/**
 * Expectations for 5 second tune time and 1 segment buffered before delivery
 */

 // Slow start: Can achieve 1 at the highest (pre-flight), slight drop to build buffer, back to top.
struct Expect5s1SegHighBR : highBitrate {
    Expect5s1SegHighBR() {
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[2].m_bufferDuration = 7000;
        m_bitrateExpectations[3].m_bufferDuration = 8000;
        m_bitrateExpectations[4].m_bufferDuration = 9000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;

    }
} _5s1SegHighBR;

// low bitrate, small buffer = always on low
struct Expect5s1SegLowBR : lowBitrate {
    Expect5s1SegLowBR() {
        // first seg in the buffer
        m_bitrateExpectations[2].m_bufferDuration = 6000;
        m_bitrateExpectations[3].m_bufferDuration = 7000;
        m_bitrateExpectations[4].m_bufferDuration = 8000;
        m_bitrateExpectations[5].m_bufferDuration = 9000;
    }
} _5s1SegLowBR;

// long start on mid range = start med, med/low mix to build up buffer
struct Expect5s1SegMidBR : midrange {
    Expect5s1SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 1500000; // one up from lowest since we now have a tune time
        m_bitrateExpectations[1].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[2].m_bufferDuration = 7223;
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[3].m_bufferDuration = 8057;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[4].m_bufferDuration = 8891;
        m_bitrateExpectations[4].m_expectedBandwidth = 1000000; // not loving the fact we have to drop down here then go up extra, but we're still in buffer fill
        m_bitrateExpectations[5].m_bufferDuration = 11114;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    };
} _5s1SegMidBR;

// slow start with low bitrate then sudden increase = start low and jump up
struct Expect5s1SegIncBR : bitrateIncreasing {
    Expect5s1SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 6000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 7000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // increase during this transfer
        m_bitrateExpectations[4].m_bufferDuration = 11800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // 2 rung jump
        m_bitrateExpectations[5].m_bufferDuration = 15800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // another 2 rung jump
    }
} _5s1SegIncBR;

// quick start with sudden decrease = start low, work way up, timeout, drop to appropriate level.
struct Expect5s1SegDecBR : bitrateDecreasing {
    Expect5s1SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[2].m_bufferDuration = 7000;
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_bufferDuration = 8000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000; // bw drops during this one
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 7000; // gone down as last seg was cancelled
        m_bitrateExpectations[4].m_expectedBandwidth = 200000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;
    }
} _5s1SegDecBR;

const bitrateTest* test5sTarget1SegBufferedExpectations[] = { &_5s1SegHighBR, &_5s1SegLowBR, &_5s1SegMidBR, &_5s1SegIncBR, &_5s1SegDecBR };
INSTANTIATE_TEST_CASE_P(preflight, test5sTarget1SegBuffered, testing::ValuesIn(test5sTarget1SegBufferedExpectations));

/**
 * Epectations for 5 second target tune time and 2 segment for min buffer before delivery
 */

 // buffer 2 as relatively quickly then work way up
struct Expect5s2SegHighBR : highBitrate {
    Expect5s2SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1000000; // still a middle rep before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000; // 2 full segs buffered before starting
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000; // this means we can go straight to 2mbps
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[4].m_bufferDuration = 12000;
        m_bitrateExpectations[5].m_bufferDuration = 13000;
    }

} _5s2SegHighBR;

// buffer 2 within 5s (impossible at this bitrate) then stay on lowest due to low bandwidth
struct Expect5s2SegLowBR : lowBitrate {
    Expect5s2SegLowBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[4].m_bufferDuration = 12000;
        m_bitrateExpectations[5].m_bufferDuration = 13000;
        m_bitrateExpectations[5].m_expectedBandwidth = 200000;
    }
} _5s2SegLowBR;


// buffer 2, mid range bandwidth = slowly work way up
struct Expect5s2SegMidBR : midrange {
    Expect5s2SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 500000; // Low-ish rate before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000; // 2 full segs buffered before starting
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000; // this means we can go straight to most appropriate bitrate
        m_bitrateExpectations[3].m_bufferDuration = 10834;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[4].m_bufferDuration = 11668;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 12502;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    }

}_5s2SegMidBR;

struct Expect5s2SegIncBR : bitrateIncreasing {
    Expect5s2SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // buffer level increases during this segment
        m_bitrateExpectations[4].m_bufferDuration = 15800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000; // two rung jump
        m_bitrateExpectations[5].m_bufferDuration = 19800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000; // another two rung jump

    }
} _5s2SegIncBR;

struct Expect5s2SegDecBR : bitrateDecreasing {
    Expect5s2SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1000000;
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_bufferDuration = 11000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 10000; // gone down as last seg was cancelled
        m_bitrateExpectations[4].m_expectedBandwidth = 500000;
        m_bitrateExpectations[5].m_bufferDuration = 10000;
    }
} _5s2SegDecBR;


const bitrateTest* test5sTarget2SegBufferedExpectations[] = { &_5s2SegHighBR, &_5s2SegLowBR, &_5s2SegMidBR, &_5s2SegIncBR, &_5s2SegDecBR };
INSTANTIATE_TEST_CASE_P(preflight, test5sTarget2SegBuffered, testing::ValuesIn(test5sTarget2SegBufferedExpectations));

/**
 * Expectations for 5 second tune time and 3 segments buffered before delivery. This is a lot to buffer, so will start lower, but can then continue
 * from appropriate level straight away
 */

 // buffer 3 within 5 seconds on 2.5mbps
struct Expect5s3SegHighBR : highBitrate {
    Expect5s3SegHighBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 500000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 500000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;  // 3 full segs buffered before starting
        m_bitrateExpectations[4].m_bufferDuration = 16000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
    }

} _5s3SegHighBR;

// buffer 2 then stay on lowest due to low bandwidth
struct Expect5s3SegLowBR : lowBitrate {
    Expect5s3SegLowBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[4].m_bufferDuration = 16000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
    }
} _5s3SegLowBR;


// buffer 2, mid range bandwidth = slowly work way up
struct Expect5s3SegMidBR : midrange {
    Expect5s3SegMidBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 500000; // still on lowest before playback starts
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 500000;
        m_bitrateExpectations[3].m_bufferDuration = 15000; // 3 full segs buffered before starting
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;// this means we can go straight to most appropriate bitrate
        m_bitrateExpectations[4].m_bufferDuration = 15834;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 16668;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;
    }
}_5s3SegMidBR;

struct Expect5s3SegIncBR : bitrateIncreasing {
    Expect5s3SegIncBR() {
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 100000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // Bandwidth increases during this download
        m_bitrateExpectations[4].m_bufferDuration = 19800;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000;
        m_bitrateExpectations[5].m_bufferDuration = 23800;
        m_bitrateExpectations[5].m_expectedBandwidth = 2000000;

    }
} _5s3SegIncBR;

struct Expect5s3SegDecBR : bitrateDecreasing {
    Expect5s3SegDecBR() {
        m_bitrateExpectations[0].m_expectedBandwidth = 500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 500000;
        m_bitrateExpectations[2].m_bufferDuration = 10000;
        m_bitrateExpectations[2].m_expectedBandwidth = 500000;
        m_bitrateExpectations[3].m_bufferDuration = 15000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        m_bitrateExpectations[3].m_expectTimeout = 0;
        m_bitrateExpectations[3].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations[4].m_bufferDuration = 14000;
        // Just because the below looks strange:  We are configured for 3segs/15secs in the buffer. 14s in the buffer, 500kbps bandwidth.
        // We dont want to drop below 10s (so we go back to the target buffer level after download, i.e. 4s to fetch a segment. Thus
        // the 500kbps representation is just too high, so get one at 200k before going back to the 500kbps subchannel.
        m_bitrateExpectations[4].m_expectedBandwidth = 200000;
        m_bitrateExpectations[5].m_bufferDuration = 17000;
        m_bitrateExpectations[5].m_expectedBandwidth = 500000;

    }
} _5s3SegDecBR;

const bitrateTest* test5sTarget3SegBufferedExpectations[] = { &_5s3SegHighBR, &_5s3SegLowBR, &_5s3SegMidBR, &_5s3SegIncBR, &_5s3SegDecBR };
INSTANTIATE_TEST_CASE_P(preflight, test5sTarget3SegBuffered, testing::ValuesIn(test5sTarget3SegBufferedExpectations));

void doPreflightSetup(BandwidthPolicy& myPolicy, const BitsPerSecond& restoreRate) {
    myPolicy.setEstimatedSegmentDuration(5000);
    // Mimic the restore session API
    const int buffLength = BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE;
    char sessionRestoreBuffer[buffLength];
    memset(sessionRestoreBuffer, 0, sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t));
    memcpy(sessionRestoreBuffer + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t), &restoreRate, sizeof(BitsPerSecond));
    myPolicy.restoreSessionStatus(sessionRestoreBuffer, &buffLength);
}

void BandwidthPolicyTest::runScenario(porting::vector<bitrateExpectation> expectations, bool satisfiedPreflightBuffer = false) {

    bool first = !satisfiedPreflightBuffer;
    SegmentCount sc(0, 10, 10);
    DurationMs interReqTime = 0;
    for (porting::vector<bitrateExpectation>::const_iterator iter = expectations.begin(); iter != expectations.end(); ++iter) {
        EXPECT_EQ(iter->m_bufferDuration, m_myPolicy.getBufferDuration());
        if (iter->m_newState != -1) {
            EXPECT_EQ(iter->m_newState, getState(m_myPolicy).getState());
        }
        EXPECT_EQ(iter->m_expectedBandwidth, m_myPolicy.getSubchannel(first, sc, interReqTime).getLabelledBitrateAsbps());
        first = false;
        EXPECT_EQ(0, interReqTime);

        m_myPolicy.getDownloadTimeout();
        const int bitsInSegment = iter->m_expectedBandwidth * (iter->m_duration / MILLISECONDS_IN_SECOND);
        // Rate measurements and timeout checks happen roughly every 500 - 1000 milliseconds.  Use 1000 for simplicity in this.
        int loopCount = 1;
        bool timeoutRequired = false;
        DurationMs timeOfTransferRemainingMs = bitsInSegment / (iter->m_transferRate / MILLISECONDS_IN_SECOND);

        // In a real session we'd want to call "startingSegmentDownload" at this point to start the interRequestTimer.
        // Since we are faking time, we will instead need to update it manually
        updateInterRequestTime(m_myPolicy, timeOfTransferRemainingMs);

        while (timeOfTransferRemainingMs > 1000 && !timeoutRequired) {
            // set experienced bandwidth
            m_myPolicy.setObservedTransferRate(iter->m_transferRate, 5000, NULL);

            if (satisfiedPreflightBuffer) {
                // remove a second (or remaining amount) from the buffer
                m_myPolicy.setBufferDurationMs(m_myPolicy.getBufferDuration() - 1000);
                // Make sure we haven't underflowed
                EXPECT_TRUE(m_myPolicy.getBufferDuration() != 0);
            }

            // check for timeout
            timeoutRequired = m_myPolicy.isTimeoutRequired((iter->m_transferRate / 8) * loopCount,
                1000, bitsInSegment / 8,
                m_myPolicy.getUpdatedDownloadTimeout(1000 * loopCount) + (1000 * loopCount),
                sc);
            timeOfTransferRemainingMs -= 1000;
            ++loopCount;
        }
        if (iter->m_expectTimeout != -1) {
            EXPECT_TRUE(timeoutRequired);
            EXPECT_EQ(iter->m_timeoutReason, m_myPolicy.getTimeoutReason());
            // TODO, need to notifyTimeout here?
        }
        else {
            EXPECT_FALSE(timeoutRequired);
            m_myPolicy.setObservedTransferRate(iter->m_transferRate, 5000, NULL, 0, true);
            DurationMs bufferChange = iter->m_duration;
            if (satisfiedPreflightBuffer) {
                bufferChange -= timeOfTransferRemainingMs;
            }
            m_myPolicy.setBufferDurationMs(m_myPolicy.getBufferDuration() + bufferChange);
            if (m_myPolicy.getBufferDuration() >= m_config.m_config._selection._tune._minContentBufferedMs) {
                satisfiedPreflightBuffer = true;
            }
        }
        m_myPolicy.beginNextSegment();
    }

}

TEST_P(test0sTarget1SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test0sTarget2SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test0sTarget3SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test1sTarget1SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test1sTarget2SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test1sTarget3SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test5sTarget1SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test5sTarget2SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}
TEST_P(test5sTarget3SegBuffered, preflight) {
    doPreflightSetup(m_myPolicy, GetParam()->m_bitrateExpectations.begin()->m_transferRate);
    runScenario(GetParam()->m_bitrateExpectations);
}

//Lookahead tests: The below expectations begin once panda is in use, after leaving transition state.

struct LookaheadHigh : highBitrate {
    LookaheadHigh() {
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[1].m_bufferDuration = 21000;
        m_bitrateExpectations[2].m_bufferDuration = 22000;
        m_bitrateExpectations[3].m_bufferDuration = 23000;
        m_bitrateExpectations[4].m_bufferDuration = 24000;
        m_bitrateExpectations[5].m_bufferDuration = 25000;
        m_bitrateExpectations.push_back(maxTferRate());
        m_bitrateExpectations[6].m_newState = ABR_SELECTION_STATE_LOOKAHEAD;
        m_bitrateExpectations[6].m_bufferDuration = 26000;

    }
} _lookaheadHigh;

// low bitrate lookahead test would normally be here, but no point, would never reach lookahead!

// midrange with panda will take a very long time to reach lookahead, panda will stop it going above average rate
struct LookaheadMidrange : midrange {
    LookaheadMidrange() {
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[0].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[1].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[1].m_bufferDuration = 20834;
        m_bitrateExpectations[2].m_bufferDuration = 21668;
        m_bitrateExpectations[2].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[3].m_bufferDuration = 22502;
        m_bitrateExpectations[3].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[4].m_bufferDuration = 23336;
        m_bitrateExpectations[4].m_expectedBandwidth = 1500000;
        m_bitrateExpectations[5].m_bufferDuration = 24170;
        m_bitrateExpectations[5].m_expectedBandwidth = 1500000; // Agressive would have gone up back here. More high BR content, but never reaching lookahead
        m_bitrateExpectations.push_back(bitrateExpectation(25004, 1800000, 1500000, -1, 5000));
        m_bitrateExpectations[6].m_newState = ABR_SELECTION_STATE_LOOKAHEAD;
        m_bitrateExpectations.push_back(bitrateExpectation(25838, 1800000, 1500000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(26672, 1800000, 1500000, -1, 5000));
    };
} _lookaheadMidrange;

// Bitrate increase test. Nothing controversial expected here
struct LookaheadIncreasing : bitrateIncreasing {
    LookaheadIncreasing() {
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[1].m_bufferDuration = 21000;
        m_bitrateExpectations[2].m_bufferDuration = 22000;
        m_bitrateExpectations[3].m_expectedBandwidth = 100000; // on this DL go from 125k ->2.5M
        m_bitrateExpectations[3].m_bufferDuration = 23000;
        m_bitrateExpectations[4].m_bufferDuration = 27800;
        m_bitrateExpectations[4].m_expectedBandwidth = 100000; // average now at 830K, buffer level 27s but still on lowest cause:Panda :/
        m_bitrateExpectations[4].m_newState = ABR_SELECTION_STATE_LOOKAHEAD;
        m_bitrateExpectations[5].m_bufferDuration = 32600;
        m_bitrateExpectations[5].m_expectedBandwidth = 200000; // Finally a 1 rung jump... Still pretty rubbish cause:Panda :/
        // This may be highlighting our Addative increase value is too small
    }
} _lookaheadIncreasing;

// Bitrate drop just before entering lookahead
struct PreLookaheadDecreasing : bitrateDecreasing {
    PreLookaheadDecreasing() {
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[1].m_bufferDuration = 21000;
        m_bitrateExpectations[2].m_bufferDuration = 22000;
        m_bitrateExpectations[3].m_bufferDuration = 23000;
        m_bitrateExpectations[3].m_expectedBandwidth = 2000000;
        // buffer large enough to not require timeout and not risk underflow
        m_bitrateExpectations[4].m_bufferDuration = 8000;
        m_bitrateExpectations[4].m_expectedBandwidth = 500000;
        m_bitrateExpectations[5].m_bufferDuration = 8000;
    }
} _preLookaheadDecreasing;


// Sudden drop that does not require a timeout, but will result in us moving back to buffer fill mode, where downward probing is allowed
struct InLookaheadSuddenDrop : bitrateTest {
    InLookaheadSuddenDrop() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(7, maxTferRate(5000));
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[1].m_bufferDuration = 21000;
        m_bitrateExpectations[2].m_bufferDuration = 22000;
        m_bitrateExpectations[3].m_bufferDuration = 23000;
        m_bitrateExpectations[4].m_bufferDuration = 24000;
        m_bitrateExpectations[5].m_bufferDuration = 25000;
        m_bitrateExpectations[6].m_newState = ABR_SELECTION_STATE_LOOKAHEAD;
        m_bitrateExpectations[6].m_bufferDuration = 26000;

        // Drop network to 500k
        m_bitrateExpectations.push_back(bitrateExpectation(27000, 500000, 2000000, -1, 5000)); // bitrate drops in this transfer, but can still complete
        m_bitrateExpectations.push_back(bitrateExpectation(12000, 500000, 1000000, -1, 5000)); // depleated buffer, Panda (again, questionable?) averaging bandwidth to 1.7mbps
        m_bitrateExpectations[8].m_newState = ABR_SELECTION_STATE_BUFFER_FILL;
        m_bitrateExpectations.push_back(bitrateExpectation(7000, 500000, 500000, -1, 5000));
    }
} _inLookaheadSuddenDrop;

// the aim of this test is to show that when we stay in lookahead, even if the average bandwidth drops below the top rung,
// we will not go down until we leave lookahead state
struct InLookaheadSmallDrop : bitrateTest {
    InLookaheadSmallDrop() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(9, maxTferRate(5000));
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[1].m_bufferDuration = 21000;
        m_bitrateExpectations[2].m_bufferDuration = 22000;
        m_bitrateExpectations[3].m_bufferDuration = 23000;
        m_bitrateExpectations[4].m_bufferDuration = 24000;
        m_bitrateExpectations[5].m_bufferDuration = 25000;
        m_bitrateExpectations[6].m_bufferDuration = 26000;
        m_bitrateExpectations[6].m_newState = ABR_SELECTION_STATE_LOOKAHEAD;
        m_bitrateExpectations[7].m_bufferDuration = 27000;
        m_bitrateExpectations[8].m_bufferDuration = 28000;

        // set new rate at 1.6.  Panda should want to drop due to fair share, we will keep it on the same while in lookahead.
        m_bitrateExpectations.push_back(bitrateExpectation(29000, 1600000, 2000000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(27750, 1600000, 2000000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(26500, 1600000, 2000000, -1, 5000));
        m_bitrateExpectations.push_back(bitrateExpectation(25250, 1600000, 2000000, -1, 5000));
        // During the above transfer, the buffer will drop below the 20s boundary and move back to buffer fill, override will stop.
        m_bitrateExpectations.push_back(bitrateExpectation(24000, 1600000, 1500000, -1, 5000));
        m_bitrateExpectations[13].m_newState = ABR_SELECTION_STATE_BUFFER_FILL;
        m_bitrateExpectations.push_back(bitrateExpectation(24313, 1600000, 1500000, -1, 5000));
    };

} _inLookaheadSmallDrop;

// We will not timeout in lookahead, as the buffer is healthy and it may be a blip.  But we will time out if our buffer drains back into
// buffer fill state, and we still feel a timeout is required.
struct InLookaheadHugeDropToTimeout : bitrateTest {
    InLookaheadHugeDropToTimeout() {
        m_bitrateExpectations = porting::vector<bitrateExpectation>(7, maxTferRate(5000));
        m_bitrateExpectations[0].m_bufferDuration = 20000;
        m_bitrateExpectations[1].m_bufferDuration = 21000;
        m_bitrateExpectations[2].m_bufferDuration = 22000;
        m_bitrateExpectations[3].m_bufferDuration = 23000;
        m_bitrateExpectations[4].m_bufferDuration = 24000;
        m_bitrateExpectations[5].m_bufferDuration = 25000;
        m_bitrateExpectations[6].m_newState = ABR_SELECTION_STATE_LOOKAHEAD;
        m_bitrateExpectations[6].m_bufferDuration = 26000;

        // Drop network to 120k. This drop is so low that we will time out once we move back to buffer fill.
        m_bitrateExpectations.push_back(bitrateExpectation(27000, 120000, 2000000, 0, 5000));
        m_bitrateExpectations[7].m_timeoutReason = BandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW;
        m_bitrateExpectations.push_back(bitrateExpectation(19000, 120000, 100000, -1, 5000)); // due to timeout, panda wont make this decision
        m_bitrateExpectations[8].m_newState = ABR_SELECTION_STATE_BUFFER_FILL;
        m_bitrateExpectations.push_back(bitrateExpectation(19834, 120000, 100000, -1, 5000)); // panda is back, and sticks to lowest as is sensible
    }
} _inLookaheadHugeDropToTimeout;


// the preflight configuration is irrelative as it will be skipped past, using 1s & 1seg.
typedef BandwidthPolicyTestWithPreflightOptions<1000, 0, 5000> testLookahead;
const bitrateTest* testLookaheadScenarios[] = {&_lookaheadHigh, &_lookaheadMidrange, &_lookaheadIncreasing, &_preLookaheadDecreasing, &_inLookaheadSuddenDrop, &_inLookaheadSmallDrop, &_inLookaheadHugeDropToTimeout };
INSTANTIATE_TEST_CASE_P(lookahead, testLookahead, testing::ValuesIn(testLookaheadScenarios));


TEST_P(testLookahead, lookahead) {
    // We want to test panda as that is what everyone uses
    m_config.m_config._strategyType = ABR_STRATEGY_COOPERATIVE;
    configureStrategy(m_myPolicy);

    // Speed through the setup and first 5 segments on the starting bitrate
    // so we will be in buffer fill by the start of the actual test
    porting::vector<bitrateExpectation> expectations = GetParam()->m_bitrateExpectations;
    m_myPolicy.setEstimatedSegmentDuration(5000);
    // Mimic the restore session API
    const int buffLength = BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE;
    char sessionRestoreBuffer[buffLength];
    memset(sessionRestoreBuffer, 0, sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t));
    memcpy(sessionRestoreBuffer + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t), &(expectations.begin()->m_transferRate), sizeof(BitsPerSecond));
    m_myPolicy.restoreSessionStatus(sessionRestoreBuffer, &buffLength);
    SegmentCount sc(0, 10, 10);
    DurationMs interReqTime = 0;
    for (int i = 0; i < 5; ++i) {
        m_myPolicy.getSubchannel(false, sc, interReqTime);
        m_myPolicy.setObservedTransferRate(expectations.begin()->m_expectedBandwidth, 5000, NULL, 0, true);
        m_myPolicy.beginNextSegment();

        // we dont care about this, just make it so we end up with 20s in the buffer at the end
        m_myPolicy.setBufferDurationMs(i * 5000, 0);
    }

    runScenario(expectations, true);
}

}   // namespace abr


