#include "PandaBandwidthPolicyTest.h"
#include "Casts.h"
#include "ConsumerCallback.h"

namespace abr {

static const DurationMs defaultSegmentDuration = 4000;
static const DurationMs defaultTargetBufferLevel = 16000;

/**
 * A struct for the ABR session configuration options.
 */
ConfigStr::ConfigStr() {
    memset(&m_config, 0, sizeof(m_config));
    m_config._afterChangeTuneTimeMs = 600;
    m_config._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    m_config._ptsBurstAdaptationMs = 0;

    m_config._panda._flags = ABR_SESSION_CONFIG::PANDA::ENABLED;
    m_config._panda._probeBandwidth = 700000;
    m_config._panda._probeConvergenceRate = static_cast<unsigned long>(0.7 * 100);
    m_config._panda._bufferConvergenceRate = static_cast<unsigned long>(0.3 * 100);
    m_config._panda._upshiftSafetyMargin = static_cast<unsigned long>(0.1 * 100);
    m_config._panda._smoothingConvergenceRate = static_cast<unsigned long>(0.4 * 100);
    m_config._panda._targetBufferLevel = defaultTargetBufferLevel;
}

PandaBandwidthPolicyTest::PandaBandwidthPolicyTest() :
    m_config(),
    m_sc(0),
    m_dc(m_sc),
    m_myPolicy(m_sc, m_dc, m_config.m_config, false),
    m_cc(0, 4, 5)
{

    // create the list of available sub channel bit rates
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

/* Even though the test fixture is a friend to BandwidthPolicy, the
sub-tests are not, so they will need accessor functions to test things... */
void PandaBandwidthPolicyTest::setCurrentBitrate(BitsPerSecond bitrate) {
    //this->m_myPolicy.setCurrentBitrate(bitrate);
}

DurationMs downloadTime(BitsPerSecond actualBandwidth, DurationMs segmentDuration, BitsPerSecond subchannelBandwidth) {
    return static_cast<DurationMs>((subchannelBandwidth * segmentDuration) / actualBandwidth);
}

// this represents a downloadable segment - several of these are put together in a vector to be used by the test
struct pandaBitrateExpectation {
    DurationMs m_lastSegmentDownloadTime; // time that it took for the last segment to download in ms
    BitsPerSecond m_lastActualBandwidth;  // the actual measured bandwidth of the last segment downloaded in bps
    DurationMs m_segmentDuration;  // duration of this segment (chunk) in ms
    BitsPerSecond m_expectedBitrateSelection; // the bitrate selection the PANDA algorithm is expected to make in bps
    DurationMs m_expectedTargetInterRequestTime; // time from the start of the next download from the start of the previous download

    pandaBitrateExpectation(BitsPerSecond lastActualBandwidth,
                            DurationMs segmentDuration,
                            BitsPerSecond lastBitrateSelection,
                            BitsPerSecond expectedBitrateSelection = 0,
                            DurationMs expectedTargetInterRequestTime = 0) :
        m_lastSegmentDownloadTime(downloadTime(lastActualBandwidth, segmentDuration, lastBitrateSelection)),
        m_lastActualBandwidth(lastActualBandwidth),
        m_segmentDuration(segmentDuration),
        m_expectedBitrateSelection((expectedBitrateSelection == 0) ? 1000000 : expectedBitrateSelection),
        m_expectedTargetInterRequestTime(expectedTargetInterRequestTime)
    {
    }
};

// base class used for a Panda bitrate test type
struct basePandaBitrateTest {
    porting::vector<pandaBitrateExpectation> m_pandaBitrateExpectations;
    BitsPerSecond m_initialAvailableBandwidth;
};

struct TestExpectation
{
    int availableBitrate;
    int bitrateExpectation;
    int ttExpectation;
    TestExpectation(int avB, int bExp, int ttExp = defaultSegmentDuration)
        : availableBitrate(avB), bitrateExpectation(bExp), ttExpectation(ttExp)
    {}
};

// basic test to simulate middling conditions on the network
// Compare to HTML sim with Segment Duration=4, K=0.7 and B0=16
// with subchannels "0.1, 0.2, 0.5, 1, 1.5, 2"
// and network "[1.2 @ 0]"
struct basicPandaBitrateTest : basePandaBitrateTest {
    basicPandaBitrateTest() {
        m_initialAvailableBandwidth = 1200000;
        const TestExpectation expectations[] = {
            TestExpectation(1200000, 1000000, 4000), // 0
            TestExpectation(1200000, 1000000, 4000), // 1
            TestExpectation(1200000, 1000000, 4000), // 2
            TestExpectation(1200000, 1000000, 4000), // 3
            TestExpectation(1200000, 1000000, 4000), // 4
            TestExpectation(1200000, 1000000, 4000)  // 5
        };
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        for(size_t i = 0; i < sizeof(expectations)/sizeof(expectations[0]); ++i) {
            m_pandaBitrateExpectations.push_back(
                pandaBitrateExpectation(expectations[i].availableBitrate, defaultSegmentDuration, bitrateSelection,
                expectations[i].bitrateExpectation, expectations[i].ttExpectation));
            bitrateSelection = expectations[i].bitrateExpectation;
        }
    }
};


// Test below looks at a lower download time and a high bandwidth to simulate a quick lightly loaded network
// should see bandwidth choices at the top end bitrates of the available subchannels
// Compare to HTML sim with Segment Duration=4, K=0.7 and B0=16
// with subchannels "0.1, 0.2, 0.5, 1, 1.5, 2"
// and network "[2.5 @ 0]"
struct fastNetworkPandaBitrateTest : basePandaBitrateTest {
    fastNetworkPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(2500000, 2000000, 4000), // 0
            TestExpectation(2500000, 2000000, 4000), // 1
            TestExpectation(2500000, 2000000, 4000), // 2
            TestExpectation(2500000, 2000000, 4000), // 3
            TestExpectation(2500000, 2000000, 4000), // 4
            TestExpectation(2500000, 2000000, 4000)  // 5
        };
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        for(size_t i = 0; i < sizeof(expectations)/sizeof(expectations[0]); ++i) {
            m_pandaBitrateExpectations.push_back(
                pandaBitrateExpectation(expectations[i].availableBitrate, defaultSegmentDuration, bitrateSelection,
                expectations[i].bitrateExpectation, expectations[i].ttExpectation));
            bitrateSelection = expectations[i].bitrateExpectation;
        }
    }
};

// Test a gradual decline in network speed
// As bandwidth falls new bitrates are selected and inter request time drops
// Compare to HTML sim with Segment Duration=4, K=0.7 and B0=16
// with subchannels "0.1, 0.2, 0.5, 1, 1.5, 2"
// and network "[2.5 @ 0], [2.4 @ 24], [2.3 @ 28], [2.2 @ 32], [2.1 @ 36], [2.0 @ 40], [1.9 @ 44], [1.8 @ 48], [1.7 @ 52], [1.6 @ 56], [1.5 @ 60], [1.4 @ 64], [1.3 @ 68], [1.2 @ 72], [1.1 @ 76], [1.0 @ 80], [0.9 @ 84], [0.8 @ 88], [0.7 @ 92], [0.6 @ 96], [0.5 @ 100], [0.4 @ 104]"
struct gradualDegadationPandaBitrateTest : basePandaBitrateTest {
    gradualDegadationPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(2500000, 2000000, 4000), // 0
            TestExpectation(2400000, 2000000, 4036), // 1
            TestExpectation(2300000, 2000000, 4097), // 2
            TestExpectation(2200000, 2000000, 4171), // 3
            TestExpectation(2100000, 2000000, 4251), // 4
            TestExpectation(2000000, 2000000, 4331), // 5
            TestExpectation(1900000, 2000000, 4410), // 6
            TestExpectation(1800000, 1500000, 3462), // 7
            TestExpectation(1700000, 1500000, 3724), // 8
            TestExpectation(1600000, 1500000, 3954), // 9
            TestExpectation(1500000, 1500000, 4153), // 10
            TestExpectation(1400000, 1500000, 4317), // 11
            TestExpectation(1300000, 1000000, 3076), // 12
            TestExpectation(1200000, 1000000, 3416), // 13
            TestExpectation(1100000, 1000000, 3715), // 14
            TestExpectation(1000000, 1000000, 3981), // 15
            TestExpectation(900000, 1000000, 4217), // 16
            TestExpectation(800000, 500000, 2329), // 17
            TestExpectation(700000, 500000, 2800), // 18
            TestExpectation(600000, 500000, 3209), // 19
            TestExpectation(500000, 500000, 3579), // 20
            TestExpectation(400000, 500000, 4007), // 21
            TestExpectation(400000, 200000, 1821), // 22
            TestExpectation(400000, 200000, 2479), // 23
            TestExpectation(400000, 200000, 2997), // 24
            TestExpectation(400000, 200000, 3360), // 25
            TestExpectation(400000, 200000, 3603), // 26
            TestExpectation(400000, 200000, 3761), // 27
            TestExpectation(400000, 200000, 3860), // 28
            TestExpectation(400000, 200000, 3920), // 29
            TestExpectation(400000, 200000, 3955), // 30
            TestExpectation(400000, 200000, 3975), // 31
            TestExpectation(400000, 200000, 3987), // 32
            TestExpectation(400000, 200000, 3993), // 33
            TestExpectation(400000, 200000, 3997), // 34
            TestExpectation(400000, 200000, 3998), // 35
            TestExpectation(400000, 200000, 4000), // 36
            TestExpectation(400000, 200000, 4000), // 37
            TestExpectation(400000, 200000, 4000), // 38
            TestExpectation(400000, 200000, 4000), // 39
            TestExpectation(400000, 200000, 4000)  // 40
        };
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        for(size_t i = 0; i < sizeof(expectations)/sizeof(expectations[0]); ++i) {
            m_pandaBitrateExpectations.push_back(
                pandaBitrateExpectation(expectations[i].availableBitrate, defaultSegmentDuration, bitrateSelection, 
                expectations[i].bitrateExpectation, expectations[i].ttExpectation));
            bitrateSelection = expectations[i].bitrateExpectation;
        }
    }
};

// Test a gradual improvement in network speed
// As bandwidth rises new bitrates are selected
// Compare to HTML sim with Segment Duration=4, K=0.07 and B0=10
// with subchannels "0.1, 0.2, 0.5, 1, 1.5, 2"
// and network "[0.4 @ 0], [0.5 @ 24], [0.55 @ 28], [0.6 @ 32], [0.65 @ 36], [0.7 @ 40], [0.8 @ 44], [0.9 @ 48], [1.0 @ 52], [1.1 @ 56], [1.2 @ 56], [1.3 @ 60], [1.4 @ 64], [1.5 @ 64], [1.6 @ 68], [1.7 @ 72]"
struct gradualImprovementPandaBitrateTest : basePandaBitrateTest {
    gradualImprovementPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(400000, 200000, 4000), // 0
            TestExpectation(500000, 200000, 3870), // 1
            TestExpectation(550000, 200000, 3759), // 2
            TestExpectation(600000, 200000, 3692), // 3
            TestExpectation(650000, 200000, 3661), // 4
            TestExpectation(700000, 500000, 5670), // 5
            TestExpectation(800000, 500000, 4620), // 6
            TestExpectation(900000, 500000, 4153), // 7
            TestExpectation(1000000, 500000, 3891), // 8
            TestExpectation(1100000, 500000, 3736), // 9
            TestExpectation(1200000, 500000, 3649), // 10
            TestExpectation(1300000, 500000, 3607), // 11
            TestExpectation(1400000, 1000000, 5274), // 12
            TestExpectation(1500000, 1000000, 4496), // 13
            TestExpectation(1600000, 1000000, 4137), // 14
            TestExpectation(1700000, 1000000, 3935), // 15
            TestExpectation(1700000, 1000000, 3858), // 16
            TestExpectation(1700000, 1000000, 3843), // 17
            TestExpectation(1700000, 1000000, 3855), // 18
            TestExpectation(1700000, 1500000, 5070), // 19
            TestExpectation(1700000, 1500000, 4722), // 20
            TestExpectation(1700000, 1500000, 4494), // 21
            TestExpectation(1700000, 1500000, 4339), // 22
            TestExpectation(1700000, 1500000, 4235), // 23
            TestExpectation(1700000, 1500000, 4162), // 24
            TestExpectation(1700000, 1500000, 4113), // 25
            TestExpectation(1700000, 1500000, 4079), // 26
            TestExpectation(1700000, 1500000, 4054), // 27
            TestExpectation(1700000, 1500000, 4038), // 28
            TestExpectation(1700000, 1500000, 4026), // 29
            TestExpectation(1700000, 1500000, 4019), // 30
            TestExpectation(1700000, 1500000, 4013), // 31
            TestExpectation(1700000, 1500000, 4009), // 32
            TestExpectation(1700000, 1500000, 4006), // 33
            TestExpectation(1700000, 1500000, 4005), // 34
            TestExpectation(1700000, 1500000, 4003), // 35
            TestExpectation(1700000, 1500000, 4002), // 36
            TestExpectation(1700000, 1500000, 4002), // 37
            TestExpectation(1700000, 1500000, 4001), // 38
            TestExpectation(1700000, 1500000, 4001), // 39
            TestExpectation(1700000, 1500000, 4000)  // 40
        };
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        
        for(size_t i = 0; i < sizeof(expectations)/sizeof(expectations[0]); ++i) {
            m_pandaBitrateExpectations.push_back(
                pandaBitrateExpectation(expectations[i].availableBitrate, defaultSegmentDuration, bitrateSelection, 
                    expectations[i].bitrateExpectation, expectations[i].ttExpectation));
            bitrateSelection = expectations[i].bitrateExpectation;
        }
    }
};

// Test a sudden drop of network speed from 1.6 Mb/s to 0.6 Mb/s
// Buffer level will fall and inter-request time will drop until buffer level returns to target level
// Compare to HTML sim with Segment Duration=4, K=0.7 and B0=16
// with subchannels "0.1, 0.2, 0.5, 1, 1.5, 2"
// and network "[1.6 @ 0], [0.6 @ 24]"
struct suddenDropPandaBitrateTest : basePandaBitrateTest {
    suddenDropPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(1600000, 1500000, 4000), // 0
            TestExpectation(600000, 100000, 2051), // 1
            TestExpectation(600000, 100000, 1755), // 2
            TestExpectation(600000, 100000, 1831), // 3
            TestExpectation(600000, 200000, 3738), // 4
            TestExpectation(600000, 200000, 2702), // 5
            TestExpectation(600000, 200000, 2765), // 6
            TestExpectation(600000, 200000, 2935), // 7
            TestExpectation(600000, 200000, 3119), // 8
            TestExpectation(600000, 200000, 3291), // 9
            TestExpectation(600000, 200000, 3442), // 10
            TestExpectation(600000, 500000, 5678), // 11
            TestExpectation(600000, 500000, 5069), // 12
            TestExpectation(600000, 500000, 4708), // 13
            TestExpectation(600000, 500000, 4479), // 14
            TestExpectation(600000, 500000, 4326), // 15
            TestExpectation(600000, 500000, 4223), // 16
            TestExpectation(600000, 500000, 4154), // 17
            TestExpectation(600000, 500000, 4106), // 18
            TestExpectation(600000, 500000, 4074), // 19
            TestExpectation(600000, 500000, 4051), // 20
            TestExpectation(600000, 500000, 4035), // 21
            TestExpectation(600000, 500000, 4025), // 22
            TestExpectation(600000, 500000, 4017), // 23
            TestExpectation(600000, 500000, 4012), // 24
            TestExpectation(600000, 500000, 4008), // 25
            TestExpectation(600000, 500000, 4006), // 26
            TestExpectation(600000, 500000, 4004), // 27
            TestExpectation(600000, 500000, 4003), // 28
            TestExpectation(600000, 500000, 4002), // 29
            TestExpectation(600000, 500000, 4001), // 30
            TestExpectation(600000, 500000, 4001), // 31
            TestExpectation(600000, 500000, 4001), // 32
            TestExpectation(600000, 500000, 4001), // 33
            TestExpectation(600000, 500000, 4000), // 34
            TestExpectation(600000, 500000, 4000), // 35
            TestExpectation(600000, 500000, 4000)  // 36
        };
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        
        for(size_t i = 0; i < sizeof(expectations)/sizeof(expectations[0]); ++i) {
            m_pandaBitrateExpectations.push_back(
                pandaBitrateExpectation(expectations[i].availableBitrate, defaultSegmentDuration, bitrateSelection, 
                expectations[i].bitrateExpectation, expectations[i].ttExpectation));
            bitrateSelection = expectations[i].bitrateExpectation;
        }
    }
};


// list the test types here
typedef ::testing::Types<basicPandaBitrateTest, 
                         fastNetworkPandaBitrateTest, 
                         gradualDegadationPandaBitrateTest, 
                         gradualImprovementPandaBitrateTest,
                         suddenDropPandaBitrateTest> myPandaTypes;

// set up a typed test case
TYPED_TEST_CASE(PandaBandwidthPolicyTypedTest, myPandaTypes);

// this is the code than runs test on the test data types above - it runs for each basePandaBitrateTest type listed in myPandaTypes
TYPED_TEST(PandaBandwidthPolicyTypedTest, checkPandaBitrateDecisions) {
    // this test is only testing a single bandwidth policy: PandaBandwidthPolicy - which will always be in NORMAL_PLAYBACK state
    TypeParam theTest = this->theTest;
    DurationMs targetInterRequestTime;
    // Pre-test setup to push information into Panda algorithm so that its averages are prepared for a
    // steady-state with downloads starting every 4 seconds for 4 second segments and a stable bandwidth 
    int bufferDuration = defaultTargetBufferLevel;
    int nextDownloadTime = defaultSegmentDuration;
    int lastTargetInterRequestTime = defaultSegmentDuration;

    int initialSegmentDownloadTime = theTest.m_pandaBitrateExpectations.begin()->m_lastSegmentDownloadTime;
    int initialSegmentDuration = theTest.m_pandaBitrateExpectations.begin()->m_segmentDuration;
    //BitsPerSecond initialActualBandwidth = theTest.m_pandaBitrateExpectations.begin()->m_lastActualBandwidth;
    BitsPerSecond initialActualBandwidth = theTest.m_initialAvailableBandwidth;

    this->m_myPolicy.setObservedTransferRate(initialActualBandwidth, initialSegmentDownloadTime, 0);
    this->m_myPolicy.setEstimatedSegmentDuration(initialSegmentDuration);

    // loop to stabilize the targetInterRequestTime
    for (int loopNum=0; loopNum<1000; loopNum++) {
        nextDownloadTime = porting::max(lastTargetInterRequestTime, initialSegmentDownloadTime);
        bufferDuration += (initialSegmentDuration - nextDownloadTime);
        if(bufferDuration < 0) { 
            bufferDuration = 0; 
        }
        this->m_myPolicy.setBufferDurationMs(bufferDuration);

        // trigger the PANDA policy to execute the algorithm
        SubChannel selectedSubChannel = this->m_myPolicy.getSubchannel(false, this->m_cc, targetInterRequestTime);
        if (targetInterRequestTime == defaultSegmentDuration) {
            break;
        }
        this->m_myPolicy.beginNextSegment();
        lastTargetInterRequestTime = targetInterRequestTime;
    }
    EXPECT_TRUE(this->usedPandaAlgorithm());
    // If we've looped 1000 times and we haven't reached the defaultSegmentDuration, exit
    ASSERT_TRUE(targetInterRequestTime == defaultSegmentDuration);

    // loop around each segment in the test data to simulate the various network environments
    int loopNum=0;
    for (porting::vector<pandaBitrateExpectation>::iterator it = theTest.m_pandaBitrateExpectations.begin(); 
         it != theTest.m_pandaBitrateExpectations.end(); it++, loopNum++) {
        SCOPED_TRACE(testing::Message() << "Segment " << loopNum); // this will add scope information to any failure messages
        
        // calculate buffer level based on inter-request time and download time
        nextDownloadTime = porting::max(lastTargetInterRequestTime, it->m_lastSegmentDownloadTime);
        bufferDuration += it->m_segmentDuration;
        bufferDuration -= nextDownloadTime;
        if(bufferDuration < 0) { bufferDuration = 0; }
        // update the policy with the effects of the simulated network from the expectations data
        // for a new download the lowest bitrate will be used and the initial values derived from that.
        this->m_myPolicy.setBufferDurationMs(bufferDuration);
        this->m_myPolicy.setObservedTransferRate(it->m_lastActualBandwidth, it->m_lastSegmentDownloadTime, 0);
        this->m_myPolicy.setEstimatedSegmentDuration(it->m_segmentDuration);

        // trigger the PANDA policy to execute the algorithm
        // get the inter-Request time that's just been calculated in the getSubchannel call
        SubChannel selectedSubChannel = this->m_myPolicy.getSubchannel(false, this->m_cc, targetInterRequestTime);
        this->m_myPolicy.beginNextSegment();
        
        // test against the expectations
        EXPECT_EQ(it->m_expectedBitrateSelection, selectedSubChannel.getLabelledBitrateAsbps());
        EXPECT_EQ(it->m_expectedTargetInterRequestTime, targetInterRequestTime);
        lastTargetInterRequestTime = targetInterRequestTime;
    }
}

}   // namespace abr


