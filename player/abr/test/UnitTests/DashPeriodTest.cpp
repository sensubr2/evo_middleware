/* Copyright (c) Synamedia. All rights reserved */
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "AbrCommon.h"
#include "DashPeriod.h"
#include "DashSegmentInfo.h"

#include "gtest/gtest.h"

namespace abr {
namespace dash {

struct LimitingTestCase {
    porting::vector<DashPeriod::LimitingAttributes> reps;
    porting::uint64_t periodEnd;
    porting::int64_t slack;
    porting::int64_t spread;
    LimitingTestCase(porting::vector<DashPeriod::LimitingAttributes> reps, porting::uint64_t periodEnd, porting::int64_t slack)
        : reps(reps), periodEnd(periodEnd), slack(slack)
    {
        porting::uint64_t emax = porting::numeric_limits<uint64_t>::min(),
                          emin = porting::numeric_limits<uint64_t>::max();
        for (porting::vector<DashPeriod::LimitingAttributes>::const_iterator i = reps.begin(); i != reps.end(); i++) {
            emax = porting::max(emax, i->start+i->duration);
            emin = porting::min(emin, i->start+i->duration);
        }
        spread = llabs(static_cast<int64_t>(emax) - static_cast<int64_t>(emin));
    };
};

class DashPeriodTest {
public:
  static DashPeriod::LimitingAttributes mk(porting::uint64_t count, porting::uint64_t start, porting::uint64_t duration,
                                    porting::string desc) {
      DashPeriod::LimitingAttributes m = { count, start, duration, porting::shared_ptr<DashSegmentInfo>(), desc };
      return m;
  };
};

class DashPeriodTestLimiting : public DashPeriodTest, public ::testing::TestWithParam<LimitingTestCase> {};

TEST_P(DashPeriodTestLimiting, testLimitingForSynch) {
    LimitingTestCase tc = GetParam();
    porting::vector<DashPeriod::LimitingAttributes> repNew = tc.reps;
    DashPeriod::LimitingAttributes::limitSegmentCount(repNew, tc.periodEnd, tc.spread, tc.slack);
    for (size_t s = tc.reps.size(); s > 0; --s) {
        if (tc.reps[s - 1].desc.rfind("X") == porting::string::npos) {
            EXPECT_EQ(tc.reps[s - 1].count, repNew[s - 1].count);
        } else {
            EXPECT_EQ(tc.reps[s - 1].count-1, repNew[s - 1].count);
        }
    }
}

// The 'expectation' is encoded in the 'description' string. The ones ending in X are expected
// to have a segment dropped.
porting::list<LimitingTestCase> limitingTestCases = porting::list_of<LimitingTestCase>
    // Basic, One rep has a whole segment sticking out and by large enough amount relative to segment duration.
    // |(11801 - pend) - 6000| < slack.
    //                   :
    // A   [-------------]
    // S   [-----------|-:----------] Remove
    // V   [--|------------]
    // S   [----------|--:---------] (Just within the inward slack).
    //        Period end :
    (LimitingTestCase(porting::list_of<DashPeriod::LimitingAttributes>
                      (DashPeriodTest::mk(10,     0, 6000, "1" ))
                      (DashPeriodTest::mk(10,  5801, 6000, "2X"))  // Ones ending in 'X' are expected to have the count reduced.
                      (DashPeriodTest::mk(10,   200, 6000, "3" ))
                      (DashPeriodTest::mk(10,  5800, 6000, "4" )), /* period End */ 6000, /* slack */ 200))

    // There is spread <= slack.
    //                   :
    // A   [------------|:-----------]
    // A   [------------|:-------------]
    // S   [------------|:-----------]
    // V   [------------|:-----------]
    //        Period End :         ->|-|<- Spread not enough.
    (LimitingTestCase(porting::list_of<DashPeriod::LimitingAttributes>
                      (DashPeriodTest::mk(10, 6000, 6000, "1" ))
                      (DashPeriodTest::mk(10, 6000, 6200, "2" ))
                      (DashPeriodTest::mk(10, 6000, 6000, "3" ))
                      (DashPeriodTest::mk(10, 6000, 6000, "4" )), 6001, 200))

    // There is spread <= slack.
    //                   :
    // A   [------------|:-----------] Remove
    // A   [------------|:--------------] Remove
    // S   [------------|:-----------] Remove
    // V   [------------|:-----------] Remove
    //        Period End :         ->|--|<- Spread enough.
    (LimitingTestCase(porting::list_of<DashPeriod::LimitingAttributes>
                      (DashPeriodTest::mk(10, 6000, 6000, "1X" ))
                      (DashPeriodTest::mk(10, 6000, 6201, "2X" ))
                      (DashPeriodTest::mk(10, 6000, 6000, "3X" ))
                      (DashPeriodTest::mk(10, 6000, 6000, "4X" )), 6001, 200))

    // There is spread > slack.
    //                    :
    // A   [-------------|:-------------] Remove
    // A   [-------------|:--------------] Remove
    // S   [-----------|--:-----------]
    // V   [------------|-:------------] Remove.
    //         Period End :
    (LimitingTestCase(porting::list_of<DashPeriod::LimitingAttributes>
                      (DashPeriodTest::mk(10, 6000, 6000, "1X" ))
                      (DashPeriodTest::mk(10, 6000, 6101, "2X" ))
                      (DashPeriodTest::mk(10, 5801, 6000, "3"  )) // Too far into the period to remove.
                      (DashPeriodTest::mk(10, 5802, 6000, "4X" )),
                      6001, 200))
    ;

INSTANTIATE_TEST_CASE_P(DashPeriodTestLimiting, DashPeriodTestLimiting, ::testing::ValuesIn(limitingTestCases));

} // namespace dash
} // namespace abr

#endif // ABR_ENABLE_DASH_MPD_SUPPORT
