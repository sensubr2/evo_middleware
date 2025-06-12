#include "PandaBandwidthPolicyTest.h"
#include "Casts.h"
#include "ConsumerCallback.h"
#include "PandaSettings.h"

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
    m_config._cappedBufferLevelMs = defaultTargetBufferLevel;
    m_config._selection._transitionPoints._maxBufferMs = defaultTargetBufferLevel;
    m_config._strategyType = ABR_STRATEGY_COOPERATIVE;

    TestSetPandaSettings(abr::PANDA_APPLY_VOD, PandaSettings::getDefaultVod());
    TestSetPandaSettings(abr::PANDA_APPLY_LIVE, PandaSettings::getDefaultLive());
}

PandaBandwidthPolicyTest::PandaBandwidthPolicyTest() :
    m_config(),
    m_sc(0),
    m_dc(m_sc),
    m_myPolicy(m_sc, m_dc, m_config.m_config, m_abrCallbacks),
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
        subchan._bitrateBps = subchan._bitrate * 1000;
        subchan._canBeSelected = 1;
        subchan._horizontalRes = 704;
        subchan._verticalRes = 576;
        subchannels.push_back(subchan);

    }
    // most (all?) clients use unpaced now, our BW tests should reflect this.
    m_myPolicy.setIsUnpaced(true);
    m_myPolicy.setSubchannelBitrates(subchannels, false);
}

PandaBandwidthPolicyTest::~PandaBandwidthPolicyTest() {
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
    Primitive<bool> m_isLive;
    Primitive<DurationMs> m_targetBufferDuration;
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
struct basicVodPandaBitrateTest : basePandaBitrateTest {
    basicVodPandaBitrateTest() {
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

struct basicLivePandaBitrateTest : basePandaBitrateTest {
    basicLivePandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(1200000, 1000000, 4000), // 0
            TestExpectation(1200000, 1000000, 4000), // 1
            TestExpectation(1200000, 1000000, 4000), // 2
            TestExpectation(1200000, 1000000, 4000), // 3
            TestExpectation(1200000, 1000000, 4000), // 4
            TestExpectation(1200000, 1000000, 4000)  // 5
        };
        m_isLive = true;
        m_targetBufferDuration = 3 * defaultSegmentDuration;
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        for (size_t i = 0; i < sizeof(expectations) / sizeof(expectations[0]); ++i) {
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
struct fastNetworkVodPandaBitrateTest : basePandaBitrateTest {
    fastNetworkVodPandaBitrateTest() {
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
struct fastNetworkLivePandaBitrateTest : basePandaBitrateTest {
    fastNetworkLivePandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(2500000, 2000000, 4000), // 0
            TestExpectation(2500000, 2000000, 4000), // 1
            TestExpectation(2500000, 2000000, 4000), // 2
            TestExpectation(2500000, 2000000, 4000), // 3
            TestExpectation(2500000, 2000000, 4000), // 4
            TestExpectation(2500000, 2000000, 4000)  // 5
        };
        m_isLive = true;
        m_targetBufferDuration = 3 * defaultSegmentDuration;
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        for (size_t i = 0; i < sizeof(expectations) / sizeof(expectations[0]); ++i) {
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
struct gradualDegadationVodPandaBitrateTest : basePandaBitrateTest {
    gradualDegadationVodPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(2500000, 2000000, 4000), // 0
            TestExpectation(2400000, 2000000, 4015), // 1
            TestExpectation(2300000, 2000000, 4034), // 2
            TestExpectation(2200000, 2000000, 4055), // 3
            TestExpectation(2100000, 2000000, 4074), // 4
            TestExpectation(2000000, 2000000, 4093), // 5
            TestExpectation(1900000, 2000000, 4018), // 6
            TestExpectation(1800000, 2000000, 3773), // 7
            TestExpectation(1700000, 2000000, 3341), // 8
            TestExpectation(1600000, 2000000, 2697), // 9
            TestExpectation(1500000, 1500000,  787), // 10
            TestExpectation(1400000, 1500000,  721), // 11
            TestExpectation(1300000, 1500000,  379), // 12
            TestExpectation(1200000, 1500000,    0), // 13
            TestExpectation(1100000, 1500000,    0), // 14
            TestExpectation(1000000, 1000000,    0), // 15
            TestExpectation(900000,  1000000,    0), // 16
            TestExpectation(800000,   500000,    0), // 17
            TestExpectation(700000,   500000,    0), // 18
            TestExpectation(600000,   500000,    0), // 19
            TestExpectation(500000,   500000,    0), // 20
            TestExpectation(400000,   500000,    0), // 21
            TestExpectation(400000,   200000,    0), // 22
            TestExpectation(400000,   200000,    0), // 23
            TestExpectation(400000,   200000,    0), // 24
            TestExpectation(400000,   200000,    0), // 25
            TestExpectation(400000,   200000,  514), // 26
            TestExpectation(400000,   200000, 2114), // 27
            TestExpectation(400000,   200000, 3622), // 28
            TestExpectation(400000,   200000, 3925), // 29
            TestExpectation(400000,   200000, 3985), // 30
            TestExpectation(400000,   200000, 3997), // 31
            TestExpectation(400000,   200000, 3999), // 32
            TestExpectation(400000,   200000, 4000), // 33
            TestExpectation(400000,   200000, 4000), // 34
            TestExpectation(400000,   200000, 4000), // 35
            TestExpectation(400000,   200000, 4000), // 36
            TestExpectation(400000,   200000, 4000), // 37
            TestExpectation(400000,   200000, 4000), // 38
            TestExpectation(400000,   200000, 4000), // 39
            TestExpectation(400000,   200000, 4000)  // 40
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
struct gradualDegadationLivePandaBitrateTest : basePandaBitrateTest {
    gradualDegadationLivePandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(2500000, 2000000, 4000), // 0
            TestExpectation(2400000, 2000000, 4016), // 1
            TestExpectation(2300000, 2000000, 4044), // 2
            TestExpectation(2200000, 2000000, 4085), // 3
            TestExpectation(2100000, 2000000, 4136), // 4
            TestExpectation(2000000, 2000000, 4194), // 5
            TestExpectation(1900000, 2000000, 4256), // 6
            TestExpectation(1800000, 2000000, 4300), // 7
            TestExpectation(1700000, 2000000, 4326), // 8
            TestExpectation(1600000, 2000000, 4332), // 9
            TestExpectation(1500000, 1500000, 3288), // 10
            TestExpectation(1400000, 1500000, 3407), // 11
            TestExpectation(1300000, 1500000, 3465), // 12
            TestExpectation(1200000, 1500000, 3463), // 13
            TestExpectation(1100000, 1500000, 2009), // 14
            TestExpectation(1000000, 1000000,    9), // 15
            TestExpectation(900000,  1000000,    0), // 16
            TestExpectation(800000,   500000,    0), // 17
            TestExpectation(700000,   500000,    0), // 18
            TestExpectation(600000,   500000,  375), // 19
            TestExpectation(500000,   500000,  375), // 20
            TestExpectation(400000,   500000,    0), // 21
            TestExpectation(400000,   200000,    0), // 22
            TestExpectation(400000,   200000,  375), // 23
            TestExpectation(400000,   200000, 1756), // 24
            TestExpectation(400000,   200000, 2056), // 25
            TestExpectation(400000,   200000, 2348), // 26
            TestExpectation(400000,   200000, 2596), // 27
            TestExpectation(400000,   200000, 2806), // 28
            TestExpectation(400000,   200000, 2985), // 29
            TestExpectation(400000,   200000, 3138), // 30
            TestExpectation(400000,   200000, 3267), // 31
            TestExpectation(400000,   200000, 3377), // 32
            TestExpectation(400000,   200000, 3470), // 33
            TestExpectation(400000,   200000, 3550), // 34
            TestExpectation(400000,   200000, 3617), // 35
            TestExpectation(400000,   200000, 3675), // 36
            TestExpectation(400000,   200000, 3724), // 37
            TestExpectation(400000,   200000, 3765), // 38
            TestExpectation(400000,   200000, 3800), // 39
            TestExpectation(400000,   200000, 3830), // 40
            TestExpectation(400000,   200000, 3856), // 41
            TestExpectation(400000,   200000, 3877), // 42
            TestExpectation(400000,   200000, 3896), // 43
            TestExpectation(400000,   200000, 3911), // 44
            TestExpectation(400000,   200000, 3925), // 45
            TestExpectation(400000,   200000, 3936), // 46
            TestExpectation(400000,   200000, 3946), // 47
            TestExpectation(400000,   200000, 3954), // 48
            TestExpectation(400000,   200000, 3961), // 49
            TestExpectation(400000,   200000, 3966), // 50
            TestExpectation(400000,   200000, 3971), // 51
            TestExpectation(400000,   200000, 3976), // 52
            TestExpectation(400000,   200000, 3979), // 53
            TestExpectation(400000,   200000, 3983), // 54
            TestExpectation(400000,   200000, 3985), // 55
            TestExpectation(400000,   200000, 3987), // 56
            TestExpectation(400000,   200000, 3989), // 57
            TestExpectation(400000,   200000, 3991), // 58
            TestExpectation(400000,   200000, 3992), // 59
            TestExpectation(400000,   200000, 3994), // 60
            TestExpectation(400000,   200000, 3994), // 61
            TestExpectation(400000,   200000, 3995), // 62
            TestExpectation(400000,   200000, 3996), // 63
            TestExpectation(400000,   200000, 3997), // 64
            TestExpectation(400000,   200000, 3997), // 65
            TestExpectation(400000,   200000, 3998), // 66
            TestExpectation(400000,   200000, 3998), // 67
            TestExpectation(400000,   200000, 3998), // 68
            TestExpectation(400000,   200000, 3998), // 69
            TestExpectation(400000,   200000, 3999), // 70
            TestExpectation(400000,   200000, 3999), // 71
            TestExpectation(400000,   200000, 3999), // 72
            TestExpectation(400000,   200000, 3999), // 73
            TestExpectation(400000,   200000, 3999), // 74
            TestExpectation(400000,   200000, 4000), // 75
            TestExpectation(400000,   200000, 4000), // 76
            TestExpectation(400000,   200000, 4000), // 77
            TestExpectation(400000,   200000, 4000), // 78
            TestExpectation(400000,   200000, 4000), // 79
            TestExpectation(400000,   200000, 4000), // 80
        };
        m_isLive = true;
        m_targetBufferDuration = 3 * defaultSegmentDuration;
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;
        for (size_t i = 0; i < sizeof(expectations) / sizeof(expectations[0]); ++i) {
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
struct gradualImprovementVodPandaBitrateTest : basePandaBitrateTest {
    gradualImprovementVodPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(400000,   200000, 4000), // 0
            TestExpectation(500000,   200000, 3980), // 1
            TestExpectation(550000,   200000, 3961), // 2
            TestExpectation(600000,   200000, 3943), // 3
            TestExpectation(650000,   200000, 3932), // 4
            TestExpectation(700000,   200000, 3925), // 5
            TestExpectation(800000,   200000, 3919), // 6
            TestExpectation(900000,   200000, 3913), // 7
            TestExpectation(1000000,  200000, 3910), // 8
            TestExpectation(1100000,  200000, 3899), // 9
            TestExpectation(1200000,  500000, 5975), // 10
            TestExpectation(1300000,  500000, 4158), // 11
            TestExpectation(1400000,  500000, 3712), // 12
            TestExpectation(1500000,  500000, 3732), // 13
            TestExpectation(1600000,  500000, 3758), // 14
            TestExpectation(1700000,  500000, 3769), // 15
            TestExpectation(1700000,  500000, 3785), // 16
            TestExpectation(1700000,  500000, 3806), // 17
            TestExpectation(1700000,  500000, 3829), // 18
            TestExpectation(1700000, 1000000, 5626), // 19
            TestExpectation(1700000, 1000000, 4127), // 20
            TestExpectation(1700000, 1000000, 3791), // 21
            TestExpectation(1700000, 1000000, 3823), // 22
            TestExpectation(1700000, 1000000, 3860), // 23
            TestExpectation(1700000, 1000000, 3883), // 24
            TestExpectation(1700000, 1000000, 3904), // 25
            TestExpectation(1700000, 1000000, 3921), // 26
            TestExpectation(1700000, 1000000, 3935), // 27
            TestExpectation(1700000, 1000000, 3946), // 28
            TestExpectation(1700000, 1000000, 3955), // 29
            TestExpectation(1700000, 1000000, 3963), // 30
            TestExpectation(1700000, 1000000, 3969), // 31
            TestExpectation(1700000, 1000000, 3974), // 32
            TestExpectation(1700000, 1000000, 3978), // 33
            TestExpectation(1700000, 1000000, 3981), // 34
            TestExpectation(1700000, 1000000, 3985), // 35
            TestExpectation(1700000, 1000000, 3987), // 36
            TestExpectation(1700000, 1500000, 5189), // 37
            TestExpectation(1700000, 1500000, 4227), // 38
            TestExpectation(1700000, 1500000, 4033), // 39
            TestExpectation(1700000, 1500000, 3999), // 40
            TestExpectation(1700000, 1500000, 3994), // 41
            TestExpectation(1700000, 1500000, 3994), // 42
            TestExpectation(1700000, 1500000, 3994), // 43
            TestExpectation(1700000, 1500000, 3995), // 44
            TestExpectation(1700000, 1500000, 3996), // 45
            TestExpectation(1700000, 1500000, 3996), // 46
            TestExpectation(1700000, 1500000, 3997), // 47
            TestExpectation(1700000, 1500000, 3998), // 48
            TestExpectation(1700000, 1500000, 3998), // 49
            TestExpectation(1700000, 1500000, 3998), // 50
            TestExpectation(1700000, 1500000, 3998), // 51
            TestExpectation(1700000, 1500000, 3999), // 52
            TestExpectation(1700000, 1500000, 3999), // 53
            TestExpectation(1700000, 1500000, 3999), // 54
            TestExpectation(1700000, 1500000, 3999), // 55
            TestExpectation(1700000, 1500000, 4000), // 56
            TestExpectation(1700000, 1500000, 3999), // 57
            TestExpectation(1700000, 1500000, 4000), // 58
            TestExpectation(1700000, 1500000, 3999), // 59
            TestExpectation(1700000, 1500000, 4000), // 60
            TestExpectation(1700000, 1500000, 4000), // 61
            TestExpectation(1700000, 1500000, 3999), // 62
            TestExpectation(1700000, 1500000, 4000), // 63
            TestExpectation(1700000, 1500000, 4000), // 64
            TestExpectation(1700000, 1500000, 4000), // 65
            TestExpectation(1700000, 1500000, 4000)  // 66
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
struct gradualImprovementLivePandaBitrateTest : basePandaBitrateTest {
    gradualImprovementLivePandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(400000,   200000, 4000), // 0
            TestExpectation(500000,   200000, 3980), // 1
            TestExpectation(550000,   200000, 3948), // 2
            TestExpectation(600000,   200000, 3906), // 3
            TestExpectation(650000,   200000, 3863), // 4
            TestExpectation(700000,   200000, 3823), // 5
            TestExpectation(800000,   200000, 3784), // 6
            TestExpectation(900000,   200000, 3747), // 7
            TestExpectation(1000000,  200000, 3714), // 8
            TestExpectation(1100000,  200000, 3674), // 9
            TestExpectation(1200000,  500000, 5731), // 10
            TestExpectation(1300000,  500000, 5238), // 11
            TestExpectation(1400000,  500000, 4733), // 12
            TestExpectation(1500000,  500000, 4371), // 13
            TestExpectation(1600000,  500000, 4102), // 14
            TestExpectation(1700000,  500000, 3899), // 15
            TestExpectation(1700000,  500000, 3749), // 16
            TestExpectation(1700000,  500000, 3645), // 17
            TestExpectation(1700000,  500000, 3576), // 18
            TestExpectation(1700000, 1000000, 5294), // 19
            TestExpectation(1700000, 1000000, 4920), // 20
            TestExpectation(1700000, 1000000, 4563), // 21
            TestExpectation(1700000, 1000000, 4321), // 22
            TestExpectation(1700000, 1000000, 4155), // 23
            TestExpectation(1700000, 1000000, 4041), // 24
            TestExpectation(1700000, 1000000, 3964), // 25
            TestExpectation(1700000, 1000000, 3914), // 26
            TestExpectation(1700000, 1000000, 3883), // 27
            TestExpectation(1700000, 1000000, 3864), // 28
            TestExpectation(1700000, 1000000, 3854), // 29
            TestExpectation(1700000, 1000000, 3851), // 30
            TestExpectation(1700000, 1000000, 3853), // 31
            TestExpectation(1700000, 1000000, 3857), // 32
            TestExpectation(1700000, 1000000, 3864), // 33
            TestExpectation(1700000, 1000000, 3872), // 34
            TestExpectation(1700000, 1000000, 3880), // 35
            TestExpectation(1700000, 1000000, 3889), // 36
            TestExpectation(1700000, 1500000, 5097), // 37
            TestExpectation(1700000, 1500000, 4923), // 38
            TestExpectation(1700000, 1500000, 4773), // 39
            TestExpectation(1700000, 1500000, 4649), // 40
            TestExpectation(1700000, 1500000, 4545), // 41
            TestExpectation(1700000, 1500000, 4458), // 42
            TestExpectation(1700000, 1500000, 4385), // 43
            TestExpectation(1700000, 1500000, 4323), // 44
            TestExpectation(1700000, 1500000, 4272), // 45
            TestExpectation(1700000, 1500000, 4229), // 46
            TestExpectation(1700000, 1500000, 4193), // 47
            TestExpectation(1700000, 1500000, 4162), // 48
            TestExpectation(1700000, 1500000, 4136), // 49
            TestExpectation(1700000, 1500000, 4115), // 50
            TestExpectation(1700000, 1500000, 4097), // 51
            TestExpectation(1700000, 1500000, 4081), // 52
            TestExpectation(1700000, 1500000, 4069), // 53
            TestExpectation(1700000, 1500000, 4058), // 54
            TestExpectation(1700000, 1500000, 4048), // 55
            TestExpectation(1700000, 1500000, 4041), // 56
            TestExpectation(1700000, 1500000, 4034), // 57
            TestExpectation(1700000, 1500000, 4029), // 58
            TestExpectation(1700000, 1500000, 4024), // 59
            TestExpectation(1700000, 1500000, 4021), // 60
            TestExpectation(1700000, 1500000, 4017), // 61
            TestExpectation(1700000, 1500000, 4015), // 62
            TestExpectation(1700000, 1500000, 4012), // 63
            TestExpectation(1700000, 1500000, 4010), // 64
            TestExpectation(1700000, 1500000, 4009), // 65
            TestExpectation(1700000, 1500000, 4007), // 66
            TestExpectation(1700000, 1500000, 4006), // 67
            TestExpectation(1700000, 1500000, 4005), // 68
            TestExpectation(1700000, 1500000, 4004), // 69
            TestExpectation(1700000, 1500000, 4004), // 70
            TestExpectation(1700000, 1500000, 4003), // 71
            TestExpectation(1700000, 1500000, 4003), // 72
            TestExpectation(1700000, 1500000, 4002), // 73
            TestExpectation(1700000, 1500000, 4002), // 74
            TestExpectation(1700000, 1500000, 4002), // 75
            TestExpectation(1700000, 1500000, 4001), // 76
            TestExpectation(1700000, 1500000, 4001), // 77
            TestExpectation(1700000, 1500000, 4001), // 78
            TestExpectation(1700000, 1500000, 4001), // 79
            TestExpectation(1700000, 1500000, 4001), // 80
            TestExpectation(1700000, 1500000, 4000), // 81
            TestExpectation(1700000, 1500000, 4000), // 82
            TestExpectation(1700000, 1500000, 4000), // 83
            TestExpectation(1700000, 1500000, 4000), // 84
        };
        m_isLive = true;
        m_targetBufferDuration = 3 * defaultSegmentDuration;
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;

        for (size_t i = 0; i < sizeof(expectations) / sizeof(expectations[0]); ++i) {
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
struct suddenDropVodPandaBitrateTest : basePandaBitrateTest {
    suddenDropVodPandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(1600000, 1500000, 4000), // 0
            TestExpectation(600000,  1000000,    0), // 1
            TestExpectation(600000,  1000000,    0), // 2
            TestExpectation(600000,   200000,    0), // 3
            TestExpectation(600000,   500000,    0), // 4
            TestExpectation(600000,   500000,    0), // 5
            TestExpectation(600000,   500000,    0), // 6
            TestExpectation(600000,   500000,    0), // 7
            TestExpectation(600000,   500000,    0), // 8
            TestExpectation(600000,   500000,    0), // 9
            TestExpectation(600000,   500000,    0), // 10
            TestExpectation(600000,   500000,  387), // 11
            TestExpectation(600000,   500000,  921), // 12
            TestExpectation(600000,   500000, 1454), // 13
            TestExpectation(600000,   500000, 1988), // 14
            TestExpectation(600000,   500000, 2521), // 15
            TestExpectation(600000,   500000, 3055), // 16
            TestExpectation(600000,   500000, 3589), // 17
            TestExpectation(600000,   500000, 3917), // 18
            TestExpectation(600000,   500000, 3984), // 19
            TestExpectation(600000,   500000, 3997), // 20
            TestExpectation(600000,   500000, 3999), // 21
            TestExpectation(600000,   500000, 4000), // 22
            TestExpectation(600000,   500000, 4000), // 23
            TestExpectation(600000,   500000, 4000), // 24
            TestExpectation(600000,   500000, 4000), // 25
            TestExpectation(600000,   500000, 4000), // 26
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
struct suddenDropLivePandaBitrateTest : basePandaBitrateTest {
    suddenDropLivePandaBitrateTest() {
        const TestExpectation expectations[] = {
            TestExpectation(1600000, 1500000, 4000), // 0
            TestExpectation(600000,  1000000,    0), // 1
            TestExpectation(600000,   200000,    0), // 2
            TestExpectation(600000,   500000,    0), // 3
            TestExpectation(600000,   500000,  337), // 4
            TestExpectation(600000,   500000, 1004), // 5
            TestExpectation(600000,   500000, 1671), // 6
            TestExpectation(600000,   500000, 2338), // 7
            TestExpectation(600000,   500000, 3005), // 8
            TestExpectation(600000,   500000, 3284), // 9
            TestExpectation(600000,   500000, 3384), // 10
            TestExpectation(600000,   500000, 3477), // 11
            TestExpectation(600000,   500000, 3555), // 12
            TestExpectation(600000,   500000, 3622), // 13
            TestExpectation(600000,   500000, 3678), // 14
            TestExpectation(600000,   500000, 3727), // 15
            TestExpectation(600000,   500000, 3768), // 16
            TestExpectation(600000,   500000, 3803), // 17
            TestExpectation(600000,   500000, 3832), // 18
            TestExpectation(600000,   500000, 3857), // 19
            TestExpectation(600000,   500000, 3879), // 20
            TestExpectation(600000,   500000, 3897), // 21
            TestExpectation(600000,   500000, 3912), // 22
            TestExpectation(600000,   500000, 3926), // 23
            TestExpectation(600000,   500000, 3937), // 24
            TestExpectation(600000,   500000, 3946), // 25
            TestExpectation(600000,   500000, 3954), // 26
            TestExpectation(600000,   500000, 3961), // 27
            TestExpectation(600000,   500000, 3967), // 28
            TestExpectation(600000,   500000, 3972), // 29
            TestExpectation(600000,   500000, 3976), // 30
            TestExpectation(600000,   500000, 3980), // 31
            TestExpectation(600000,   500000, 3983), // 32
            TestExpectation(600000,   500000, 3985), // 33
            TestExpectation(600000,   500000, 3987), // 34
            TestExpectation(600000,   500000, 3989), // 35
            TestExpectation(600000,   500000, 3991), // 36
            TestExpectation(600000,   500000, 3992), // 37
            TestExpectation(600000,   500000, 3994), // 38
            TestExpectation(600000,   500000, 3995), // 39
            TestExpectation(600000,   500000, 3995), // 40
            TestExpectation(600000,   500000, 3996), // 41
            TestExpectation(600000,   500000, 3997), // 42
            TestExpectation(600000,   500000, 3997), // 43
            TestExpectation(600000,   500000, 3998), // 44
            TestExpectation(600000,   500000, 3998), // 45
            TestExpectation(600000,   500000, 3998), // 46
            TestExpectation(600000,   500000, 3998), // 47
            TestExpectation(600000,   500000, 3999), // 48
            TestExpectation(600000,   500000, 3999), // 49
            TestExpectation(600000,   500000, 3999), // 50
            TestExpectation(600000,   500000, 3999), // 51
            TestExpectation(600000,   500000, 3999), // 52
            TestExpectation(600000,   500000, 3999), // 53
            TestExpectation(600000,   500000, 4000), // 54
            TestExpectation(600000,   500000, 4000), // 55
            TestExpectation(600000,   500000, 4000), // 56
            TestExpectation(600000,   500000, 4000), // 57
            TestExpectation(600000,   500000, 4000), // 58
        };
        m_isLive = true;
        m_targetBufferDuration = 3 * defaultSegmentDuration;
        m_initialAvailableBandwidth = expectations[0].availableBitrate;
        int bitrateSelection = expectations[0].bitrateExpectation;

        for (size_t i = 0; i < sizeof(expectations) / sizeof(expectations[0]); ++i) {
            m_pandaBitrateExpectations.push_back(
                pandaBitrateExpectation(expectations[i].availableBitrate, defaultSegmentDuration, bitrateSelection,
                                        expectations[i].bitrateExpectation, expectations[i].ttExpectation));
            bitrateSelection = expectations[i].bitrateExpectation;
        }
    }
};

// list the test types here
typedef ::testing::Types<basicVodPandaBitrateTest,
                         fastNetworkVodPandaBitrateTest,
                         gradualDegadationVodPandaBitrateTest,
                         gradualImprovementVodPandaBitrateTest,
                         suddenDropVodPandaBitrateTest,
                         basicLivePandaBitrateTest,
                         fastNetworkLivePandaBitrateTest,
                         gradualDegadationLivePandaBitrateTest,
                         gradualImprovementLivePandaBitrateTest,
                         suddenDropLivePandaBitrateTest> myPandaTypes;

// set up a typed test case
TYPED_TEST_CASE(PandaBandwidthPolicyTypedTest, myPandaTypes);

// this is the code than runs test on the test data types above - it runs for each basePandaBitrateTest type listed in myPandaTypes
TYPED_TEST(PandaBandwidthPolicyTypedTest, checkPandaBitrateDecisions) {
    // this test is only testing a single bandwidth policy: PandaBandwidthPolicy - which will always be in NORMAL_PLAYBACK state
    TypeParam theTest = this->theTest;
    // Pre-test setup to push information into Panda algorithm so that its averages are prepared for a
    // steady-state with downloads starting every 4 seconds for 4 second segments and a stable bandwidth
    DurationMs bufferDuration = theTest.m_isLive ? static_cast<DurationMs>(theTest.m_targetBufferDuration) : defaultTargetBufferLevel;
    DurationMs nextDownloadTime = defaultSegmentDuration;
    DurationMs lastTargetInterRequestTime = defaultSegmentDuration;

    this->m_sc.m_now = 0;
    this->m_myPolicy.setIsLive(theTest.m_isLive);
    this->m_myPolicy.setLiveTargetBuffer(bufferDuration);

    DurationMs initialSegmentDownloadTime = theTest.m_pandaBitrateExpectations.begin()->m_lastSegmentDownloadTime;
    DurationMs initialSegmentDuration = theTest.m_pandaBitrateExpectations.begin()->m_segmentDuration;
    //BitsPerSecond initialActualBandwidth = theTest.m_pandaBitrateExpectations.begin()->m_lastActualBandwidth;
    BitsPerSecond initialActualBandwidth = theTest.m_initialAvailableBandwidth;

    this->m_myPolicy.setObservedTransferRate(initialActualBandwidth, initialSegmentDownloadTime, 0);
    this->m_myPolicy.setEstimatedSegmentDuration(initialSegmentDuration);

    DurationMs targetInterRequestTime;
    // loop to stabilize the targetInterRequestTime
    int matchedTargetTimeCounter = 0;
    for (int loopNum=0; loopNum<1000; loopNum++) {
        nextDownloadTime = porting::max(lastTargetInterRequestTime, initialSegmentDownloadTime);
        this->m_sc.m_now += initialSegmentDownloadTime;
        this->m_myPolicy.finishedSegmentDownload();
        this->m_sc.m_now += nextDownloadTime - initialSegmentDownloadTime;
        bufferDuration += (initialSegmentDuration - nextDownloadTime);
        if(bufferDuration < 0) {
            bufferDuration = 0;
        }
        this->m_myPolicy.setBufferDurationMs(bufferDuration);

        // trigger the PANDA policy to execute the algorithm
        SubChannel selectedSubChannel = this->m_myPolicy.getSubchannel(false, this->m_cc, targetInterRequestTime);
        if (targetInterRequestTime == defaultSegmentDuration) {
            if (++matchedTargetTimeCounter == 3) {
                break;
            }
        } else {
            matchedTargetTimeCounter = 0;
        }
        this->m_myPolicy.beginNextSegment();
        this->m_myPolicy.startingSegmentDownload();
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
        this->m_sc.m_now += it->m_lastSegmentDownloadTime;
        this->m_myPolicy.finishedSegmentDownload();
        this->m_sc.m_now += nextDownloadTime - it->m_lastSegmentDownloadTime;
        bufferDuration += it->m_segmentDuration;
        bufferDuration -= nextDownloadTime;
        if(bufferDuration < 0) { bufferDuration = 0; }
        // Shouldn't underflow!
        EXPECT_GE(bufferDuration, 0);
        // update the policy with the effects of the simulated network from the expectations data
        // for a new download the lowest bitrate will be used and the initial values derived from that.
        this->m_myPolicy.finishedSegmentDownload();
        this->m_myPolicy.setBufferDurationMs(bufferDuration);
        this->m_myPolicy.setObservedTransferRate(it->m_lastActualBandwidth, it->m_lastSegmentDownloadTime, 0);
        this->m_myPolicy.setEstimatedSegmentDuration(it->m_segmentDuration);

        // trigger the PANDA policy to execute the algorithm
        // get the inter-Request time that's just been calculated in the getSubchannel call
        SubChannel selectedSubChannel = this->m_myPolicy.getSubchannel(false, this->m_cc, targetInterRequestTime);
        this->m_myPolicy.beginNextSegment();
        this->m_myPolicy.startingSegmentDownload();

        // test against the expectations
        EXPECT_EQ(it->m_expectedBitrateSelection, selectedSubChannel.getLabelledBitrateAsbps());
        EXPECT_EQ(it->m_expectedTargetInterRequestTime, targetInterRequestTime);
        lastTargetInterRequestTime = targetInterRequestTime;
    }
}


TEST_F(PandaBandwidthPolicyTest, externalTimeoutDisablesPanda) {

    // Pre-test setup to push information into Panda algorithm so that its averages are prepared for a
    // steady-state with downloads starting every 4 seconds for 4 second segments and a stable bandwidth
    DurationMs bufferDuration = defaultTargetBufferLevel;
    DurationMs nextDownloadTime = defaultSegmentDuration;
    DurationMs lastTargetInterRequestTime = defaultSegmentDuration;

    m_myPolicy.setIsLive(false);
    m_myPolicy.setIsUnpaced(true);
    BitsPerSecond initialActualBandwidth = 1200000;
    DurationMs initialSegmentDownloadTime = downloadTime(initialActualBandwidth, defaultSegmentDuration, 1000000);
    DurationMs initialSegmentDuration = defaultSegmentDuration;

    DurationMs targetInterRequestTime;
    // loop to stabilize the targetInterRequestTime
    int matchedTargetTimeCounter = 0;
    for (int loopNum = 0; loopNum < 1000; loopNum++) {
        nextDownloadTime = porting::max(lastTargetInterRequestTime, initialSegmentDownloadTime);
        m_sc.m_now += initialSegmentDownloadTime;
        m_myPolicy.finishedSegmentDownload();
        m_sc.m_now += nextDownloadTime - initialSegmentDownloadTime;
        bufferDuration += (initialSegmentDuration - nextDownloadTime);
        if (bufferDuration < 0) {
            bufferDuration = 0;
        }
        m_myPolicy.setBufferDurationMs(bufferDuration);

        // trigger the PANDA policy to execute the algorithm
        SubChannel selectedSubChannel = m_myPolicy.getSubchannel(false, m_cc, targetInterRequestTime);
        if (targetInterRequestTime == defaultSegmentDuration) {
            if (++matchedTargetTimeCounter == 3) {
                break;
            }
        } else {
            matchedTargetTimeCounter = 0;
        }
        m_myPolicy.beginNextSegment();
        m_myPolicy.startingSegmentDownload();
        lastTargetInterRequestTime = targetInterRequestTime;
    }
    EXPECT_TRUE(usedPandaAlgorithm());
    EXPECT_EQ(abr::BaseBandwidthPolicy::TIMEOUT_NONE, m_myPolicy.getTimeoutReason());
    // external timeout - act as we do when dropping to lower rate
    m_myPolicy.externallyTriggeredTimeout();
    EXPECT_FALSE(usedPandaAlgorithm());
    EXPECT_EQ(abr::BaseBandwidthPolicy::TIMEOUT_GO_TO_LOWER_BW, m_myPolicy.getTimeoutReason());
}

}   // namespace abr


