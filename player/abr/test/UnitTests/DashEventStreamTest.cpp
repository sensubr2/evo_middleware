// Copyright (c) 2019 Synamedia. All rights reserved.

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include "DashEventStreamTest.h"
#include "DashMPD.h"
#include "DashPeriod.h"
#include "DashAdaptationSet.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "DashDescriptor.h"
#include "DashEventStream.h"
#include "DashEventStreamEvent.h"

#include "GtestHelper.h"
#include "gtest/gtest.h"
#include <fstream>
#include <string>
#include "AbrCommon.h"


abr::porting::string DashEventStreamTest::test_path = "../UnitTests/TestData/mpd/";
namespace abr {

namespace dash {

TEST_F(DashEventStreamTest, test_ValidateEventStreamData) {
    const porting::string fileLocation = test_path + "stb_eventstream_example.mpd";
    DashMPD mpd = DashMPD(fileLocation,0);

    porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);

    ASSERT_TRUE(mpd.parse(doc, ""));

    //Get Ad report Event List from All Periods.
    porting::vector<ABR_DATE_RANGE_INFO> dateRangeInfo;
    mpd.getEventStreamList(dateRangeInfo,0);

    //check total event count from all periods
    EXPECT_EQ(6UL,dateRangeInfo.size());

    //validate data from 1st event
    unsigned int i = 0;
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._classId), dateRangeInfo[i]._classIdLength).c_str(), "urn:scte:scte35:2014:xml+binary");
    EXPECT_EQ(dateRangeInfo[i]._classIdLength,31UL);
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._classIdValue), dateRangeInfo[i]._classIdValueLength).c_str(), "com.synamedia.dai.tracking");
    EXPECT_EQ(dateRangeInfo[i]._classIdValueLength,26UL);
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._id), dateRangeInfo[i]._idLength).c_str(), "0");
    EXPECT_EQ(dateRangeInfo[i]._idLength,1UL);
    EXPECT_EQ(dateRangeInfo[i]._startOffset,0UL);
    EXPECT_EQ(dateRangeInfo[i]._endOffset,1UL);
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._dateRangeParams->_attrId), dateRangeInfo[i]._dateRangeParams->_attrIdLength).c_str(), "XmlData");
    EXPECT_EQ(dateRangeInfo[i]._dateRangeParams->_attrIdLength,7UL);
    const char* attrValue1= "<scte35:Binary>aHR0cHM6Ly92MGxzYml6Mzc4LmV4ZWN1dGUtYXBpLmV1LXdlc3QtMS5hbWF6b25hd3MuY29tL3Rlc3QvdHJhY2tpbmc/ZXZlbnQ9c3RhcnQmb3JpZ2luYWxVcmw9aHR0cHMlM0ElMkYlMkZwdWJhZHMuZy5kb3VibGVjbGljay5uZXQlMkZnYW1wYWQlMkZsaXZlJTJGY29udmVyc2lvbiUyRiUzRmFpJTNEQk1MZ2hIZ3JZWE1UQk44N2syZ1NHaHBxd0NQSE13YmxGQUFBQUVBRWdvZmpiS1RnQVdMdXIzWW1EQkdDX0Jib0JFek16Tm5neU5qa3NOREF3ZURNd01GOTRiV3pJQVFXcEFnY2lEeEZFSTVBLXdBSUM0QUlBNmdJbkx6WXlOek14TWprdlFWSlRRbDlFWlcxdkwwRlNVMEpmUkdWdGIxOUJUMVJIWDFacFpHVnYtQUtCMGg2UUE3QUptQU93Q2FnREFkQUVrRTdnQkFIU0JRWVF6TGJXemhLUUJnR2dCaVBZQndIZ0J4X1NDQWNJZ0dFUUFSZ04lMjZzaWdoJTNEMHVxTTYzUFpDaFklMjZsYWJlbCUzRHBhcnQydmlld2VkJTI2YWRfbXQlM0QlNUJBRF9NVCU1RCZhZFN5c3RlbT1HREZQJmFkVGl0bGU9NDgwLm1wNCZzaWQ9NDA3MTI5M2YtMGEzNi00NGIwLWE1NDEtOTNiMDMyNjFhM2ZiJnZpZD1jYW5hbHBsdXMuc2VfbXVsdGlfc3ViXzExMyZwaWQ9Y2FuYWxwbHVzLnNl</scte35:Binary>";
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._dateRangeParams->_attrValue), dateRangeInfo[i]._dateRangeParams->_attrValueLength).c_str(), attrValue1);
    EXPECT_EQ(dateRangeInfo[i]._dateRangeParams->_attrValueLength,831UL);
    EXPECT_EQ(dateRangeInfo[i]._dateRangeParamsCount,2UL);

    //validate data for last event [adbreak event]
    i = 5;
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._classId), dateRangeInfo[i]._classIdLength).c_str(), "urn:scte:scte35:2014:xml+binary");
    EXPECT_EQ(dateRangeInfo[i]._classIdLength,31UL);
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._classIdValue), dateRangeInfo[i]._classIdValueLength).c_str(), "com.synamedia.dai.adbreak");
    EXPECT_EQ(dateRangeInfo[i]._classIdValueLength,25UL);
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._id), dateRangeInfo[i]._idLength).c_str(), "100");
    EXPECT_EQ(dateRangeInfo[i]._idLength,3UL);
    EXPECT_EQ(dateRangeInfo[i]._startOffset,0UL);
    EXPECT_EQ(dateRangeInfo[i]._endOffset,32000UL);
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._dateRangeParams->_attrId), dateRangeInfo[i]._dateRangeParams->_attrIdLength).c_str(), "XmlData");
    EXPECT_EQ(dateRangeInfo[i]._dateRangeParams->_attrIdLength,7UL);
    const char* attrValue5="<scte35:Binary>YWRicmVhaw==</scte35:Binary>";
    EXPECT_STREQ(porting::string(reinterpret_cast<const char*>(dateRangeInfo[i]._dateRangeParams->_attrValue), dateRangeInfo[i]._dateRangeParams->_attrValueLength).c_str(), attrValue5);
    EXPECT_EQ(dateRangeInfo[i]._dateRangeParams->_attrValueLength,43UL);
    EXPECT_EQ(dateRangeInfo[i]._dateRangeParamsCount,2UL);
}
TEST_F(DashEventStreamTest, test_ValidateEventsTimeOffsets) {
    const porting::string fileLocation = test_path + "ad_multiperiod_example.mpd";
    DashMPD mpd = DashMPD(fileLocation,0);

    porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);

    ASSERT_TRUE(mpd.parse(doc, ""));

    //Get Ad report Event List from All Periods.
    porting::vector<ABR_DATE_RANGE_INFO> dateRangeInfo;
    mpd.getEventStreamList(dateRangeInfo,0);

    //check total event count from all periods
    EXPECT_EQ(12UL,dateRangeInfo.size());

    //validate start/end offset from 1st event of 1st Ad Period
    unsigned int i = 0;
    EXPECT_EQ(dateRangeInfo[i]._startOffset,0UL);
    EXPECT_EQ(dateRangeInfo[i]._endOffset,1UL);

    //validate dstart/end offsetata for last event of 1st Ad Period [adbreak event]
    i = 5;
    EXPECT_EQ(dateRangeInfo[i]._startOffset,0UL);
    EXPECT_EQ(dateRangeInfo[i]._endOffset,34000UL);

    //validate start/end offset from 1st event of 2nd Ad Period
    i = 6;
    EXPECT_EQ(dateRangeInfo[i]._startOffset,34000UL);
    EXPECT_EQ(dateRangeInfo[i]._endOffset,34001UL);

    i = 10;
    EXPECT_EQ(dateRangeInfo[i]._startOffset,68000UL);
    EXPECT_EQ(dateRangeInfo[i]._endOffset,68001UL);
    //endOffset should be greater then startOffset.
    EXPECT_GT(dateRangeInfo[i]._endOffset,dateRangeInfo[i]._startOffset) ;

    //validate start/end offeset for last event of 2nd Ad period [adbreak event]
    i = 11;
    EXPECT_EQ(dateRangeInfo[i]._startOffset,34000UL);
    //In Example MPD ,Duration of 1st Ad Period is 34000 and 34032 for 2nd period respectively.
    //Event Stream endOffset is sum of period durations including current period.
    EXPECT_EQ(dateRangeInfo[i]._endOffset,68032UL);
}

TEST_F(DashEventStreamTest, test_ValidateEventsTimeOffsetsLive) {
    porting::string testname = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    const porting::string fileLocation = test_path + "ldai_set_1/mpd.F1.0002.5657-5739.mpd";
    // Relative presentation times of 10 EventStream.Event elements in the specific MPD.
    const porting::vector<uint64_t> reltimes = porting::list_of<uint64_t>(0)(0)(0) // Just 3 splice points
        // Ad measurement events
        (0)(7500)(15000)(22500)(29000)(15000)
        // Ad break event
        (0);

    DashMPD mpd = DashMPD(fileLocation,0);

    porting::vector<char> doc = test::loadDocumentFromFile(fileLocation);
    ASSERT_TRUE(mpd.parse(doc, ""));

    porting::vector<ABR_DATE_RANGE_INFO> dateRangeInfo;
    const porting::uint64_t eventStreamBase = 123456789000LL;
    mpd.getEventStreamList(dateRangeInfo, eventStreamBase);
    logDateRangeInfo(testname, dateRangeInfo);


    for (unsigned int i = 0; i < dateRangeInfo.size(); ++i) {
        const ABR_DATE_RANGE_INFO &dri = dateRangeInfo[i];
        porting::string _dashPeriodIdLogStr = "";
        for (unsigned int j = 0; j < dri._dateRangeParamsCount; j++) {
            const porting::string attrId(reinterpret_cast<char *>(dri._dateRangeParams[j]._attrId),dri._dateRangeParams[j]._attrIdLength);
            if (attrId == ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID) {
                _dashPeriodIdLogStr = porting::string(reinterpret_cast<char *>(dri._dateRangeParams[j]._attrValue),dri._dateRangeParams[j]._attrValueLength);
            }
        }
        porting::uint64_t pst = mpd.getAbsoluteTimeFromPeriod(_dashPeriodIdLogStr, 0);

        // The event start time (_startOffset) is reltimes[i] relative to period start added to additional offset
        // specified call to getEventStreamList().
        EXPECT_EQ(dri._startOffset - pst - eventStreamBase, reltimes[i]);
    }
}
}
}
#endif//ABR_ENABLE_DASH_MPD_SUPPORT
