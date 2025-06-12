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
 * $Id$
 */

#include "AbrCommon.h"
#include "Casts.h"
#include "UsefulAssert.h"

#include "gtest/gtest.h"

namespace abr {

TEST(CastsTest, IsSignedTest) {
    using namespace abr::porting;

    EXPECT_TRUE(IsSigned<short>::VALUE);
    EXPECT_TRUE(IsSigned<int>::VALUE);
    EXPECT_TRUE(IsSigned<int64_t>::VALUE);
    // MSVC will allow non-integral types in compile-time constructs, gcc will not, needs C++11 constexpr?
    //EXPECT_TRUE(IsSigned<float>::VALUE);
    //EXPECT_TRUE(IsSigned<double>::VALUE);

    EXPECT_FALSE(IsSigned<unsigned short>::VALUE);
    EXPECT_FALSE(IsSigned<unsigned int>::VALUE);
    EXPECT_FALSE(IsSigned<uint64_t>::VALUE);
}

TEST(CastsTest, SaturatedMaxTest) {
    using namespace abr::porting;
    // check the max value in larger type is converted to max value in smaller type

    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<short, short>()));
    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<short, int>()));
    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<short, int64_t>()));
    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<short, unsigned short>()));
    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<short, unsigned int>()));
    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<short, uint64_t>()));

    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<int, short>()));
    EXPECT_EQ(numeric_limits<int>::max(), (saturated_max<int, int>()));
    EXPECT_EQ(numeric_limits<int>::max(), (saturated_max<int, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<int, unsigned short>()));
    EXPECT_EQ(numeric_limits<int>::max(), (saturated_max<int, unsigned int>()));
    EXPECT_EQ(numeric_limits<int>::max(), (saturated_max<int, uint64_t>()));

    EXPECT_EQ(numeric_limits<short>::max(), (saturated_max<int64_t, short>()));
    EXPECT_EQ(numeric_limits<int>::max(), (saturated_max<int64_t, int>()));
    EXPECT_EQ(numeric_limits<int64_t>::max(), (saturated_max<int64_t, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<int64_t, unsigned short>()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), (saturated_max<int64_t, unsigned int>()));
    EXPECT_EQ(numeric_limits<int64_t>::max(), (saturated_max<int64_t, uint64_t>()));

    // conversion between signed and unsigned types

    EXPECT_EQ(static_cast<unsigned short>(numeric_limits<short>::max()), (saturated_max<unsigned short, short>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<unsigned short, int>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<unsigned short, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<unsigned short, unsigned short>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<unsigned short, unsigned int>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<unsigned short, uint64_t>()));

    EXPECT_EQ(static_cast<unsigned int>(numeric_limits<short>::max()), (saturated_max<unsigned int, short>()));
    EXPECT_EQ(static_cast<unsigned int>(numeric_limits<int>::max()), (saturated_max<unsigned int, int>()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), (saturated_max<unsigned int, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<unsigned int, unsigned short>()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), (saturated_max<unsigned int, unsigned int>()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), (saturated_max<unsigned int, uint64_t>()));

    EXPECT_EQ(static_cast<uint64_t>(numeric_limits<short>::max()), (saturated_max<uint64_t, short>()));
    EXPECT_EQ(static_cast<uint64_t>(numeric_limits<int>::max()), (saturated_max<uint64_t, int>()));
    EXPECT_EQ(static_cast<uint64_t>(numeric_limits<int64_t>::max()), (saturated_max<uint64_t, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), (saturated_max<uint64_t, unsigned short>()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), (saturated_max<uint64_t, unsigned int>()));
    EXPECT_EQ(numeric_limits<uint64_t>::max(), (saturated_max<uint64_t, uint64_t>()));
}

TEST(CastsTest, SaturatedMinTest) {
    using namespace abr::porting;
    // check the min value in larger type is converted to min value in smaller type

    EXPECT_EQ(numeric_limits<short>::min(), (saturated_min<short, short>()));
    EXPECT_EQ(numeric_limits<short>::min(), (saturated_min<short, int>()));
    EXPECT_EQ(numeric_limits<short>::min(), (saturated_min<short, int64_t>()));
    EXPECT_EQ(static_cast<short>(0), (saturated_min<short, unsigned short>()));
    EXPECT_EQ(static_cast<short>(0), (saturated_min<short, unsigned int>()));
    EXPECT_EQ(static_cast<short>(0), (saturated_min<short, uint64_t>()));

    EXPECT_EQ(numeric_limits<short>::min(), (saturated_min<int, short>()));
    EXPECT_EQ(numeric_limits<int>::min(), (saturated_min<int, int>()));
    EXPECT_EQ(numeric_limits<int>::min(), (saturated_min<int, int64_t>()));
    EXPECT_EQ(static_cast<int>(0), (saturated_min<int, unsigned short>()));
    EXPECT_EQ(static_cast<int>(0), (saturated_min<int, unsigned int>()));
    EXPECT_EQ(static_cast<int>(0), (saturated_min<int, uint64_t>()));

    EXPECT_EQ(numeric_limits<short>::min(), (saturated_min<int64_t, short>()));
    EXPECT_EQ(numeric_limits<int>::min(), (saturated_min<int64_t, int>()));
    EXPECT_EQ(numeric_limits<int64_t>::min(), (saturated_min<int64_t, int64_t>()));
    EXPECT_EQ(static_cast<int64_t>(0), (saturated_min<int64_t, unsigned short>()));
    EXPECT_EQ(static_cast<int64_t>(0), (saturated_min<int64_t, unsigned int>()));
    EXPECT_EQ(static_cast<int64_t>(0), (saturated_min<int64_t, uint64_t>()));

    // unsigned min values are clamped at zero, all outputs are 0

    EXPECT_EQ(numeric_limits<unsigned short>::min(), (saturated_min<unsigned short, short>()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), (saturated_min<unsigned short, int>()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), (saturated_min<unsigned short, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), (saturated_min<unsigned short, unsigned short>()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), (saturated_min<unsigned short, unsigned int>()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), (saturated_min<unsigned short, uint64_t>()));

    EXPECT_EQ(numeric_limits<unsigned int>::min(), (saturated_min<unsigned int, short>()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), (saturated_min<unsigned int, int>()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), (saturated_min<unsigned int, int64_t>()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), (saturated_min<unsigned int, unsigned short>()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), (saturated_min<unsigned int, unsigned int>()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), (saturated_min<unsigned int, uint64_t>()));

    EXPECT_EQ(numeric_limits<uint64_t>::min(), (saturated_min<uint64_t, short>()));
    EXPECT_EQ(numeric_limits<uint64_t>::min(), (saturated_min<uint64_t, int>()));
    EXPECT_EQ(numeric_limits<uint64_t>::min(), (saturated_min<uint64_t, int64_t>()));
    EXPECT_EQ(numeric_limits<uint64_t>::min(), (saturated_min<uint64_t, unsigned short>()));
    EXPECT_EQ(numeric_limits<uint64_t>::min(), (saturated_min<uint64_t, unsigned int>()));
    EXPECT_EQ(numeric_limits<uint64_t>::min(), (saturated_min<uint64_t, uint64_t>()));
}

TEST(CastsTest, CastsTest) {
    using namespace abr::porting;

    //Check no-op conversions
    EXPECT_EQ(1, saturating_cast<int>(1));
    EXPECT_EQ(-1, saturating_cast<int>(-1));
    EXPECT_EQ(numeric_limits<int>::max(), saturating_cast<int>(numeric_limits<int>::max()));
    EXPECT_EQ(numeric_limits<int>::min(), saturating_cast<int>(numeric_limits<int>::min()));

    //Check non-saturating values are passed through
    EXPECT_EQ(1, saturating_cast<short>(static_cast<int>(1)));
    EXPECT_EQ(1, saturating_cast<short>(static_cast<unsigned int>(1)));
    EXPECT_EQ(1, saturating_cast<short>(static_cast<int64_t>(1)));
    EXPECT_EQ(1, saturating_cast<short>(static_cast<uint64_t>(1)));
    EXPECT_EQ(-1, saturating_cast<short>(static_cast<int>(-1)));
    EXPECT_EQ(-1, saturating_cast<short>(static_cast<int64_t>(-1)));
    EXPECT_EQ(0, saturating_cast<short>(static_cast<int>(0)));
    EXPECT_EQ(0, saturating_cast<short>(static_cast<unsigned int>(0)));

    EXPECT_EQ(100, saturating_cast<int>(static_cast<int>(100)));
    EXPECT_EQ(100, saturating_cast<int>(static_cast<unsigned int>(100)));
    EXPECT_EQ(100, saturating_cast<int>(static_cast<int64_t>(100)));
    EXPECT_EQ(100, saturating_cast<int>(static_cast<uint64_t>(100)));
    EXPECT_EQ(-100, saturating_cast<int>(static_cast<int>(-100)));
    EXPECT_EQ(-100, saturating_cast<int>(static_cast<int64_t>(-100)));
    EXPECT_EQ(0, saturating_cast<int>(static_cast<int64_t>(0)));
    EXPECT_EQ(0, saturating_cast<int>(static_cast<uint64_t>(0)));

    //Check saturation in 32 bits
    EXPECT_EQ(numeric_limits<short>::max(), saturating_cast<short>(numeric_limits<int>::max()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), saturating_cast<unsigned short>(numeric_limits<unsigned int>::max()));
    EXPECT_EQ(numeric_limits<short>::min(), saturating_cast<short>(numeric_limits<int>::min()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), saturating_cast<unsigned short>(numeric_limits<int>::min()));
    EXPECT_EQ(numeric_limits<short>::max(), saturating_cast<short>(numeric_limits<unsigned int>::max()));
    EXPECT_EQ(0u, saturating_cast<unsigned short>(numeric_limits<int>::min()));
    EXPECT_EQ(0u, saturating_cast<unsigned short>(-1));
    EXPECT_EQ(1, saturating_cast<short>(1));
    //Check saturation in 64 bits
    EXPECT_EQ(numeric_limits<int>::max(), saturating_cast<int>(numeric_limits<int64_t>::max()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), saturating_cast<unsigned int>(numeric_limits<uint64_t>::max()));
    EXPECT_EQ(numeric_limits<int>::min(), saturating_cast<int>(numeric_limits<int64_t>::min()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), saturating_cast<unsigned int>(numeric_limits<int64_t>::min()));
    EXPECT_EQ(numeric_limits<int>::max(), saturating_cast<int>(numeric_limits<uint64_t>::max()));
    EXPECT_EQ(0u, saturating_cast<unsigned int>(numeric_limits<int64_t>::min()));
    EXPECT_EQ(0u, saturating_cast<unsigned int>(static_cast<int64_t>(-1)));
    EXPECT_EQ(-1, saturating_cast<int>(static_cast<int64_t>(-1)));

    //Check saturation with larger target type
    EXPECT_EQ(numeric_limits<int>::max(), saturating_cast<int64_t>(numeric_limits<int>::max()));
    EXPECT_EQ(numeric_limits<int>::min(), saturating_cast<int64_t>(numeric_limits<int>::min()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), saturating_cast<int64_t>(numeric_limits<unsigned int>::max()));
    EXPECT_EQ(-1, saturating_cast<int64_t>(-1));
    EXPECT_EQ(0, saturating_cast<int64_t>(0));
    EXPECT_EQ(static_cast<uint64_t>(numeric_limits<int>::max()), saturating_cast<uint64_t>(numeric_limits<int>::max()));
    EXPECT_EQ(0u, saturating_cast<uint64_t>(numeric_limits<int>::min()));
    EXPECT_EQ(0u, saturating_cast<uint64_t>(-1));
    EXPECT_EQ(0u, saturating_cast<uint64_t>(0));
}

// make sure we get precise convertion from integer ms or nanosec values to strings
TEST(DurationTypes, ConvertDurationToString) {
    using namespace abr;
    // lexical_cast<porting::string>(DurationHelpers::Ms(9985) / 1000000000.0) produces 9.9849999999999994315658113919198513031005859375
    // this may or might not be converted to "9.985", but durationNanosToStringSeconds always produces "9.985" exactly

    EXPECT_STREQ("9.985", durationNanosToStringSeconds(DurationHelpers::Ms(9985)).c_str());
    EXPECT_STREQ("9.9850", durationNanosToStringSeconds(DurationHelpers::Ms(9985), 4, 9).c_str());
    EXPECT_STREQ("9.99", durationNanosToStringSeconds(DurationHelpers::Ms(9985), 0, 2).c_str());
    EXPECT_STREQ("9.990", durationNanosToStringSeconds(DurationHelpers::Ms(9985), 3, 2).c_str());
    EXPECT_STREQ("10.0", durationNanosToStringSeconds(DurationHelpers::Ms(9985), 1, 1).c_str());
    EXPECT_STREQ("10", durationNanosToStringSeconds(DurationHelpers::Ms(9985), 0, 0).c_str());

    EXPECT_STREQ("10.005", durationNanosToStringSeconds(DurationHelpers::Ms(10005)).c_str());
    EXPECT_STREQ("10.01", durationNanosToStringSeconds(DurationHelpers::Ms(10005), 0, 2).c_str());
    EXPECT_STREQ("10.010", durationNanosToStringSeconds(DurationHelpers::Ms(10005), 3, 2).c_str());
    EXPECT_STREQ("10.0", durationNanosToStringSeconds(DurationHelpers::Ms(10005), 1, 1).c_str());
    EXPECT_STREQ("10", durationNanosToStringSeconds(DurationHelpers::Ms(10005), 0, 0).c_str());

    // check sub-millisecond handling
    EXPECT_STREQ("10.0053333", durationNanosToStringSeconds(10005333300ull).c_str());
    EXPECT_STREQ("10.005", durationNanosToStringSeconds(10005333300ull, 0, 3).c_str());
    EXPECT_STREQ("10.0053333000", durationNanosToStringSeconds(10005333300ull, 10, 10).c_str());
    EXPECT_STREQ("10.0050000000", durationNanosToStringSeconds(10005333300ull, 10, 3).c_str());

    // check negative numbers
    EXPECT_STREQ("-9.985", durationNanosToStringSeconds(DurationHelpers::Ms(-9985)).c_str());
    EXPECT_STREQ("-9.99", durationNanosToStringSeconds(DurationHelpers::Ms(-9985), 0, 2).c_str());
    EXPECT_STREQ("-9.990", durationNanosToStringSeconds(DurationHelpers::Ms(-9985), 3, 2).c_str());
    EXPECT_STREQ("-10.0", durationNanosToStringSeconds(DurationHelpers::Ms(-9985), 1, 1).c_str());
    EXPECT_STREQ("-10", durationNanosToStringSeconds(DurationHelpers::Ms(-9985), 0, 0).c_str());
}

porting::string roundTripParseDurationNanos(porting::string str) {
    // value that is half the size of the smallest DurationNanos, to ensure rounding works as expected
    static const double epsilon = (0.5 / 1000000000);
    double durationD = porting::lexical_cast<double>(str);
    DurationNanos durationN = DurationHelpers::Secs(durationD + epsilon);
    return durationNanosToStringSeconds(durationN);
}
porting::string roundTripParseDurationMs(porting::string str) {
    // value that is half the size of the smallest DurationNanos, to ensure rounding works as expected
    static const double epsilon = (0.5 / 1000);
    double durationD = porting::lexical_cast<double>(str);
    DurationMs durationM = static_cast<DurationMs>(durationD * 1000 + epsilon);
    return durationMsToStringSeconds(durationM);
}

/**
 * Check we can regenerate string version from Duration values
 * This uses parsing found in NetworkBehaviourSim SimOptionsParser
 * M3u8ContentLoader uses separate string to Duration parser, see M3u8ContentLoaderTest testNumberConversion
*/
TEST(DurationTypes, RoundTripDuration) {
    using namespace abr;
    EXPECT_STREQ("9.985", roundTripParseDurationNanos("9.985").c_str());
    EXPECT_STREQ("9.985", roundTripParseDurationMs("9.985").c_str());

    EXPECT_STREQ("10.005", roundTripParseDurationNanos("10.005").c_str());
    EXPECT_STREQ("10.005", roundTripParseDurationMs("10.005").c_str());

    EXPECT_STREQ("10.0053333", roundTripParseDurationNanos("10.0053333").c_str());
    EXPECT_STREQ("10.005", roundTripParseDurationMs("10.0053333").c_str());

    EXPECT_STREQ("0.1", roundTripParseDurationNanos("0.1").c_str());
    EXPECT_STREQ("0.1", roundTripParseDurationMs("0.1").c_str());

    EXPECT_STREQ("0.000001", roundTripParseDurationNanos("0.000001").c_str());
    EXPECT_STREQ("0", roundTripParseDurationMs("0.000001").c_str());
}

} //namespace abr
