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
#include "UtcTimeInstantTest.h"
#include <time.h>
#include <stdlib.h>

namespace abr{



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

TEST_F(UtcTimeInstantTest, checUTCConversionWithoutFractionSeconds) {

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


TEST_F(UtcTimeInstantTest, checUTCConversionWithFractionSeconds) {

    UtcTimeInstant result = 1377588629234ULL;
    const char *timestr = "2013-08-27T07:30:29.23456Z";
    const char *timeStrToCheck = "2013-08-27T07:30:29.234Z"; // we only store milliseconds.
    UtcTimeInstant timeMs(timestr);
    EXPECT_EQ(timeMs,result);
    porting::string time = static_cast<porting::string>(timeMs);
    EXPECT_STREQ(timeStrToCheck,time.c_str());

    const char *timestr1 = "2013-08-27T11:30:29.23456+04:00";
    UtcTimeInstant timeMs1(timestr1);
    EXPECT_EQ(timeMs1,result);
    time = static_cast<porting::string>(timeMs1);
    EXPECT_STREQ(timeStrToCheck,time.c_str());

    const char *timestr2 = "2013-08-27T03:30:29.23456-04:00";
    UtcTimeInstant timeMs2(timestr2);
    EXPECT_EQ(timeMs2,result);
    time = static_cast<porting::string>(timeMs2);
    EXPECT_STREQ(timeStrToCheck,time.c_str());


    const char *timestr3 = "2013-08-27T11:30:29.23456+0400";
    UtcTimeInstant timeMs3(timestr3);
    EXPECT_EQ(timeMs3,result);
    time = static_cast<porting::string>(timeMs3);
    EXPECT_STREQ(timeStrToCheck,time.c_str());

    const char *timestr4 = "2013-08-27T03:30:29.23456-04";
    UtcTimeInstant timeMs4(timestr4);
    EXPECT_EQ(timeMs4,result);
    time = static_cast<porting::string>(timeMs4);
    EXPECT_STREQ(timeStrToCheck,time.c_str());

}


}
