/*
 * Copyright (c) 2012: NDS Limited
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

#include "UtcTimeInstant.h"
#include "Primitive.h"
#include "UtcTimeInstantTest.h"
#include "AbrCommon.h"
#include <time.h>
#include <stdlib.h>

namespace abr{

porting::string utcTimeInstantToResponseTime(UtcTimeInstant &instant);

TEST_F(UtcTimeInstantTest, UtcTimeInstantTestOperators){

    UtcTimeInstant instant = 1377588629000ULL;
    unsigned long long check = 1377588629000ULL;
    EXPECT_EQ(instant(),check);
    EXPECT_EQ(check,instant());
    EXPECT_EQ(UtcTimeInstant(check),instant());

    EXPECT_TRUE(instant == check);
    EXPECT_TRUE(check == instant);
    EXPECT_TRUE(UtcTimeInstant(check) == instant);

    EXPECT_FALSE(instant != check);
    EXPECT_FALSE(check != instant);

    EXPECT_GE(instant() , check);
    EXPECT_TRUE(instant >= check);
    EXPECT_TRUE(instant >= UtcTimeInstant(check));

    EXPECT_LE(check,instant());
    EXPECT_TRUE(instant <= check);
    EXPECT_TRUE(instant <= UtcTimeInstant(check));

    instant+= 1000ULL;

    EXPECT_EQ(instant(),(check + 1000ULL));
    EXPECT_TRUE( instant == (check + 1000ULL));
    EXPECT_TRUE( (check + 1000ULL) == instant);
    EXPECT_TRUE( UtcTimeInstant(check + 1000ULL) == instant);

    EXPECT_TRUE( instant > check);
    EXPECT_TRUE( instant() > check);
    EXPECT_TRUE( instant > UtcTimeInstant(check));

    EXPECT_TRUE( check < instant());
    EXPECT_TRUE( check < instant);
    EXPECT_TRUE( UtcTimeInstant(check) < instant);


    EXPECT_NE(instant(),check);
    EXPECT_NE(instant,check);
    EXPECT_NE(instant,UtcTimeInstant(check));
    EXPECT_NE(check,instant);

    UtcTimeInstant instant2= instant + 1000ULL;
    EXPECT_EQ(instant2,(check + 2000ULL));
    EXPECT_EQ(instant2 - 1000ULL,(check + 1000ULL));

    instant2 -= 1000ULL;
    EXPECT_EQ(instant2,(check + 1000ULL));
    EXPECT_EQ(instant2 - 1000ULL,(check ));



}


//Eg, empty string, "  ", "timestamp", "55", ...

//And strings with the right layout but invalid values, eg "2013-34-21T05:72:34Z"


TEST_F(UtcTimeInstantTest, UtcConversionWithWrongFormat) {

    UtcTimeInstant result = "";
    EXPECT_FALSE(result.isValid());
    EXPECT_EQ(result(),UTC_INSTANT_INDEFINITE);
    result = "55";
    EXPECT_FALSE(result.isValid());
    EXPECT_EQ(result(),UTC_INSTANT_INDEFINITE);
    result = "2008-12-12";
    EXPECT_FALSE(result.isValid());
    EXPECT_EQ(result(),UTC_INSTANT_INDEFINITE);
    result = "2013-34-21T05:72:34Z";
    EXPECT_FALSE(result.isValid());
    EXPECT_EQ(result(),UTC_INSTANT_INDEFINITE);


}

TEST_F(UtcTimeInstantTest, checkUTCConversionWithoutFractionSeconds) {

    UtcTimeInstant result = 1377588629000ULL;
    const char *timestr = "2013-08-27T07:30:29Z";
    UtcTimeInstant timeMs(timestr);
    EXPECT_EQ(timeMs,result);
    porting::string time = static_cast<porting::string>(timeMs);
    EXPECT_STREQ(timestr,time.c_str());

    const char *timestr1 = "2013-08-27T11:30:29+04:00";
    UtcTimeInstant timeMs1(timestr1);
    EXPECT_EQ(timeMs1,result);
    time = static_cast<porting::string>(timeMs1);
    EXPECT_STREQ(timestr,time.c_str());

    const char *timestr2 = "2013-08-27T03:30:29-04:00";
    UtcTimeInstant timeMs2(timestr2);
    EXPECT_EQ(timeMs2,result);
    time = static_cast<porting::string>(timeMs2);
    EXPECT_STREQ(timestr,time.c_str());


    const char *timestr3 = "2013-08-27T11:30:29+0400";
    UtcTimeInstant timeMs3(timestr3);
    EXPECT_EQ(timeMs3,result);
    time = static_cast<porting::string>(timeMs3);
    EXPECT_STREQ(timestr,time.c_str());

    const char *timestr4 = "2013-08-27T03:30:29-04";
    UtcTimeInstant timeMs4(timestr4);
    EXPECT_EQ(timeMs4,result);
    time = static_cast<porting::string>(timeMs4);
    EXPECT_STREQ(timestr,time.c_str());

}


TEST_F(UtcTimeInstantTest, checkUTCConversionWithFractionSeconds) {

    UtcTimeInstant target = 1377588629234ULL;
    const char *timestr = "2013-08-27T07:30:29.23456Z";
    const char *timeStrToCheck = "2013-08-27T07:30:29.234Z"; // we only store milliseconds.
    UtcTimeInstant timeMs(timestr);
    EXPECT_EQ(target, timeMs);
    porting::string time = static_cast<porting::string>(timeMs);
    EXPECT_STREQ(timeStrToCheck, time.c_str());

    const char *timestr1 = "2013-08-27T11:30:29.23456+04:00";
    UtcTimeInstant timeMs1(timestr1);
    EXPECT_EQ(target, timeMs1);
    time = static_cast<porting::string>(timeMs1);
    EXPECT_STREQ(timeStrToCheck, time.c_str());

    const char *timestr2 = "2013-08-27T03:30:29.23456-04:00";
    UtcTimeInstant timeMs2(timestr2);
    EXPECT_EQ(target, timeMs2);
    time = static_cast<porting::string>(timeMs2);
    EXPECT_STREQ(timeStrToCheck, time.c_str());


    const char *timestr3 = "2013-08-27T11:30:29.23456+0400";
    UtcTimeInstant timeMs3(timestr3);
    EXPECT_EQ(target, timeMs3);
    time = static_cast<porting::string>(timeMs3);
    EXPECT_STREQ(timeStrToCheck, time.c_str());

    const char *timestr4 = "2013-08-27T03:30:29.23456-04";
    UtcTimeInstant timeMs4(timestr4);
    EXPECT_EQ(target, timeMs4);
    time = static_cast<porting::string>(timeMs4);
    EXPECT_STREQ(timeStrToCheck, time.c_str());

    // less than 3 decimal places get expanded to 3 decimal places
    const char *timestr5 = "2013-08-27T03:30:29.23";
    UtcTimeInstant timeMs5(timestr5);
    EXPECT_EQ(1377574229230ULL, timeMs5());
    time = static_cast<porting::string>(timeMs5);
    EXPECT_STREQ("2013-08-27T03:30:29.230Z", time.c_str());

    const char *timestr6 = "2013-08-27T03:30:29.2";
    UtcTimeInstant timeMs6(timestr6);
    EXPECT_EQ(1377574229200ULL, timeMs6());
    time = static_cast<porting::string>(timeMs6);
    EXPECT_STREQ("2013-08-27T03:30:29.200Z", time.c_str());
}

TEST_F(UtcTimeInstantTest, checkTimeSinceLogic) {
    const char* timeMpdFormat1 = "2016-01-08T11:05:21";
    const char* timeResponseHeaderFormat1 = "Fri, 08 Jan 2016 11:05:21 GMT";

    const char* timeMpdFormat2 = "2016-01-08T11:06:21";
    const char* timeResponseHeaderFormat2 = "Fri, 08 Jan 2016 11:06:21 GMT";

    UtcTimeInstant mpd1(timeMpdFormat1);
    UtcTimeInstant res1(UtcTimeInstant::fromResponseString(timeResponseHeaderFormat1));
    UtcTimeInstant mpd2(timeMpdFormat2);
    UtcTimeInstant res2(UtcTimeInstant::fromResponseString(timeResponseHeaderFormat2));

    // Ensure parsing logic resolves the different formats to be the same
    EXPECT_EQ(mpd1, res1);
    EXPECT_EQ(mpd2, res2);

    // Ensure we get the right gap when comparing different formats
    EXPECT_EQ(0ULL, mpd1.getElapsedTimeToHereMs(timeResponseHeaderFormat1));
    EXPECT_EQ(60000ULL, mpd1.getElapsedTimeToHereMs(timeResponseHeaderFormat2));

    enum { HOURS_IN_DAY = 24,
    MINUTES_IN_HOUR = 60,
    SECONDS_IN_MINUTE = 60};

    // Test Leap year handling. Gap is 3 days and 6 hours
    const uint64_t ExpectedElapsedTime = ((3 * HOURS_IN_DAY) + 6) * MINUTES_IN_HOUR * SECONDS_IN_MINUTE * MILLISECONDS_IN_SECOND;

    const char* timeMpdFormatPreLeap = "2016-02-28T10:00:00";
    const char* timeResponseHeaderPreLeap = "Sun, 28 Feb 2016 10:00:00 GMT";

    const char* timeMpdPostLeap = "2016-03-02T16:00:00";
    const char* timeResponseHeaderPostLeap = "Wed, 02 Mar 2016 16:00:00 GMT";
    
    UtcTimeInstant mpdPreLeap(timeMpdFormatPreLeap);
    UtcTimeInstant resPreLeap(UtcTimeInstant::fromResponseString(timeResponseHeaderPreLeap));
    UtcTimeInstant mpdPostLeap(timeMpdPostLeap);
    UtcTimeInstant resPostLeap(UtcTimeInstant::fromResponseString(timeResponseHeaderPostLeap));

    EXPECT_EQ(mpdPreLeap, resPreLeap);
    EXPECT_EQ(mpdPostLeap, resPostLeap);

    EXPECT_EQ(0ULL, mpdPreLeap.getElapsedTimeToHereMs(timeResponseHeaderPreLeap));
    EXPECT_EQ(ExpectedElapsedTime, mpdPreLeap.getElapsedTimeToHereMs(timeResponseHeaderPostLeap));
}

TEST_F(UtcTimeInstantTest, check64bitTimes) {
    if (sizeof(time_t) > sizeof(porting::uint32_t)) {
        UtcTimeInstant result = 2223878700000ULL;
        const char *timestr = "2040-06-21T08:05:00Z";
        UtcTimeInstant timeMs(timestr);
        EXPECT_EQ(timeMs, result);
        porting::string time = static_cast<porting::string>(timeMs);
        EXPECT_STREQ(timestr, time.c_str());
    } else {
        LOG_MESSAGE("Skipping utc seek test for 2040 with 32-bit time_t - upgrade before 2038!");
    }
}

TEST_F(UtcTimeInstantTest, checkElapsedTimeToHereMsClipping) {
    //              time(0)
    //  r1    r2    now   r3    r4
    //   |-----|-----|-----|-----|---> time
    //   | 1s  |  1s |  1s | 1s  |
    UtcTimeInstant now(static_cast<porting::uint64_t>(time(0)) * MILLISECONDS_IN_SECOND);

    UtcTimeInstant r1(now() - 2000);
    UtcTimeInstant r2(now() - 1000);
    UtcTimeInstant r3(now() + 1000);
    UtcTimeInstant r4(now() + 2000);

    porting::string r1str = abr::utcTimeInstantToResponseTime(r1);
    porting::string r2str = abr::utcTimeInstantToResponseTime(r2);
    porting::string r3str = abr::utcTimeInstantToResponseTime(r3);
    porting::string r4str = abr::utcTimeInstantToResponseTime(r4);

    Primitive<porting::uint64_t> et;

    // POSITIVE ELAPSED TIME, system time ahead.
    // Response (r2str) acting as DASH' 'now', and r1 being publish time. System time well ahead of both
    et = r1.getElapsedTimeToHereMs(r2str, false);
    EXPECT_EQ(1000UL, et);

    // Response (r1str) acting as DASH' 'now', and r2 being publish time. System time well ahead of both.
    // system time will be used as 'now', instead.
    et = r2.getElapsedTimeToHereMs(r1str, false);
    EXPECT_EQ(1000UL, et);

    // POSITIVE ELAPSED TIME, system time behind
    // Response (r4str) acting as DASH' 'now', and r3 being publish time. System time behind both.
    et = r3.getElapsedTimeToHereMs(r4str, false);
    EXPECT_EQ(1000UL, et);

    // Response (r4str) acting as DASH' 'now', and r3 being publish time. System time behind both.
    et = r3.getElapsedTimeToHereMs(r4str, true); // Non-negative flag not in play.
    EXPECT_EQ(1000UL, et);

    // NEGATIVE ELAPSED TIME.
    // Response (r3str) acting as DASH' 'now', and r4 being publish time. System time behind both.
    // System time is used but it gives a negative elapsed time.
    et = r4.getElapsedTimeToHereMs(r3str, false);
    EXPECT_EQ(static_cast<porting::uint64_t>(-2000), et);

    // Response (r3str) acting as DASH' 'now', and r4 being publish time. System time behind both.
    // elapsed time forced to 0.
    et = r4.getElapsedTimeToHereMs(r3str, true);
    EXPECT_EQ(0UL, et);
}

}
