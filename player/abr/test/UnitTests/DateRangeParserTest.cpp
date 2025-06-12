#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DateRangeParserTest.h"

namespace abr {
namespace m3u8 {

porting::shared_ptr<DateRange> makeDateRange(porting::string id, porting::string className, porting::string startDate, porting::string endDate = "", porting::string duration = "", DurationMs durationMs = 0, bool endOnNext = false) {
    porting::shared_ptr<DateRange> d(new DateRange);

    d->dateRangeTag.insert(porting::pair<porting::string, porting::string>("ID", id));
    d->parsedDetails.id = id;

    if (!className.empty()) {
        d->dateRangeTag.insert(porting::pair<porting::string, porting::string>("CLASS", className));
        d->parsedDetails.className = className;
    }

    d->dateRangeTag.insert(porting::pair<porting::string, porting::string>("START-DATE", startDate));
    d->parsedDetails.startDate = UtcTimeInstant(startDate);

    if (!endDate.empty()) {
        d->dateRangeTag.insert(porting::pair<porting::string, porting::string>("END-DATE", endDate));
        d->parsedDetails.endDate = UtcTimeInstant(endDate);
        d->parsedDetails.endDateSet = true;
    }

    if (!duration.empty()) {
        d->dateRangeTag.insert(porting::pair<porting::string, porting::string>("DURATION", duration));
        d->parsedDetails.duration = durationMs;
        d->parsedDetails.duration = true;
    }

    if (endOnNext) {
        d->dateRangeTag.insert(porting::pair<porting::string, porting::string>("END-ON-NEXT", "YES"));
        d->parsedDetails.endOnNext = true;
    }

    return d;
}

TEST_F(DateRangeParserTest, filterDateRangesTest_endDate) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2016-10-16T17:18:25.000");
    DurationMs segmentDuration(5000);
    unsigned long msFromStart = 5000UL;

    // Starts before segment starts, finishes after segment ends. Applies.
    dateRanges->push_back(makeDateRange("id1", "class1", "2016-10-16T17:18:10.000", "2016-10-16T17:18:40.000"));

    // Starts before segment starts, finishes within segment time boundaries. Applies.
    dateRanges->push_back(makeDateRange("id2", "class1", "2016-10-16T17:18:10.000", "2016-10-16T17:18:33.000"));

    // Starts within segment time boundaries, finishes after segment ends. Applies.
    dateRanges->push_back(makeDateRange("id3", "class1", "2016-10-16T17:18:32.000", "2016-10-16T17:18:45.000"));

    // Starts and finishes before segment starts. Doesn't apply.
    dateRanges->push_back(makeDateRange("id4", "class1", "2016-10-16T17:18:00.000", "2016-10-16T17:18:05.000"));

    // Starts and finishes after segment ends. Doesn't apply.
    dateRanges->push_back(makeDateRange("id5", "class1", "2016-10-16T17:18:40.000", "2016-10-16T17:20:00.000"));

    // Starts before segment starts and finishes on the boundary when segment starts. Doesn't apply.
    dateRanges->push_back(makeDateRange("id6", "class2", "2016-10-16T17:18:20.000", "2016-10-16T17:18:30.000"));

    // Starts on the boundary when segment ends, finishes after segment ends. Doesn't apply.
    dateRanges->push_back(makeDateRange("id7", "class2", "2016-10-16T17:18:35.000", "2016-10-16T17:20:45.000"));

    porting::shared_ptr<DateRanges> filteredRanges = parser->filterDateRanges(dateRanges, programDateTime, segmentDuration, msFromStart);
    EXPECT_EQ(3U, filteredRanges->size()); // Three date ranges were chosen
}

TEST_F(DateRangeParserTest, filterDateRangesTest_duration) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2016-10-16T17:18:25.000");
    DurationMs segmentDuration(5000);
    unsigned long msFromStart = 5000UL;

    dateRanges->push_back(makeDateRange("id1", "class1", "2016-10-16T17:18:10.000", "", "30.0", 30000));
    dateRanges->push_back(makeDateRange("id2", "class2", "2016-10-16T17:18:20.000", "2016-10-16T17:18:30.000"));

    porting::shared_ptr<DateRanges> filteredRanges = parser->filterDateRanges(dateRanges, programDateTime, segmentDuration, msFromStart);
    EXPECT_EQ(1U, filteredRanges->size()); // Second date range was deleted
}

TEST_F(DateRangeParserTest, filterDateRangesTest_endOnNext) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2016-10-16T17:18:25.000");
    DurationMs segmentDuration(5000);
    unsigned long msFromStart = 5000UL;

    // This range applies
    dateRanges->push_back(makeDateRange("id1", "class1", "2016-10-16T17:18:10.000", "", "", 0, true));

    // Doesn't apply
    dateRanges->push_back(makeDateRange("id2", "class1", "2016-10-16T17:19:40.000", "2016-10-16T17:19:45.000"));

    // Doesn't apply
    dateRanges->push_back(makeDateRange("id3", "class1", "2016-10-16T17:18:40.000", "2016-10-16T17:18:45.000"));

    // Doesn't apply
    dateRanges->push_back(makeDateRange("id4", "class1", "2016-10-16T17:19:50.000", "2016-10-16T17:20:45.000"));

    // Doesn't apply
    dateRanges->push_back(makeDateRange("id5", "class2", "2016-10-16T17:17:00.000", "2016-10-16T17:20:00.000"));

    // This range applies
    dateRanges->push_back(makeDateRange("id6", "class2", "2016-10-16T17:18:40.000", "2016-10-16T17:20:45.000"));

    porting::shared_ptr<DateRanges> filteredRanges = parser->filterDateRanges(dateRanges, programDateTime, segmentDuration, msFromStart);
    EXPECT_EQ(2U, filteredRanges->size()); // Two date ranges were chosen
}

TEST_F(DateRangeParserTest, filterDateRangesTest_endDateUnknown) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2016-10-16T17:18:25.000");
    DurationMs segmentDuration(5000);
    unsigned long msFromStart = 5000UL;

    dateRanges->push_back(makeDateRange("id1", "class1", "2016-10-16T17:18:20.000", "2016-10-16T17:18:40.000"));

    // This date range has no end date, no duration and no END-ON-NEXT=YES. Assume it never ends.
    dateRanges->push_back(makeDateRange("id2", "class1", "2016-10-16T17:18:00.000"));

    porting::shared_ptr<DateRanges> filteredRanges = parser->filterDateRanges(dateRanges, programDateTime, segmentDuration, msFromStart);
    EXPECT_EQ(2U, filteredRanges->size()); // Nothing was deleted
}

TEST_F(DateRangeParserTest, parseTest) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2016-10-16T17:18:25.000");
    DurationMs segmentDuration(5000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));

    dateRanges->push_back(makeDateRange("id1", "class1", "2016-10-16T17:18:25.000"));
    dateRanges->push_back(makeDateRange("id2", "class2", "2016-10-16T17:18:25.000"));

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(2UL, chunkInfo._dateRangeCount);

    ABR_DATE_RANGE_INSTANCE_PARAMS_INFO param0 = chunkInfo._dateRangeInfo->_dateRangeParams[0];
    porting::string expectedId0("CLASS");
    porting::string id0((char *)(param0._attrId), param0._attrIdLength);
    EXPECT_EQ(0, expectedId0.compare(id0));
    porting::string expectedValue0("class1");
    porting::string value0((char *)(param0._attrValue), param0._attrValueLength);
    EXPECT_EQ(0, expectedValue0.compare(value0));

    ABR_DATE_RANGE_INSTANCE_PARAMS_INFO param1 = chunkInfo._dateRangeInfo->_dateRangeParams[1];
    porting::string expectedId1("ID");
    porting::string id1((char *)(param1._attrId), param1._attrIdLength);
    EXPECT_EQ(0, expectedId1.compare(id1));
    porting::string expectedValue1("id1");
    porting::string value1((char *)(param1._attrValue), param1._attrValueLength);
    EXPECT_EQ(0, expectedValue1.compare(value1));

    ABR_DATE_RANGE_INFO info0 = chunkInfo._dateRangeInfo[0];
    EXPECT_EQ(3U, info0._dateRangeParamsCount);

    ABR_DATE_RANGE_INFO info1 = chunkInfo._dateRangeInfo[1];
    EXPECT_EQ(3U, info1._dateRangeParamsCount);
}

TEST_F(DateRangeParserTest, setOffsetsTest) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    // This segment starts at 17:18:30 and finishes at 17:18:35
    UtcTimeInstant programDateTime("2016-10-16T17:18:25.000");
    DurationMs segmentDuration(5000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(5000);

    // Offsets should be: start = 2000, end = 5000
    dateRanges->push_back(makeDateRange("id1", "class1", "2016-10-16T17:18:32.000", "2016-10-16T17:18:40.000"));

    // Offsets should be: start = 0, end = 5000
    dateRanges->push_back(makeDateRange("id2", "class2", "2016-10-16T17:18:30", "2016-10-16T17:18:40.000")); // no fractional seconds in start date

    // Offsets should be: start = 2000, end = 4000
    dateRanges->push_back(makeDateRange("id3", "class3", "2016-10-16T17:18:32.000000", "2016-10-16T17:18:34.000")); // 6 digits for fractional seconds in start date

    // Offsets should be: start = 0, end = 3000
    dateRanges->push_back(makeDateRange("id4", "class4", "2016-10-16T17:18:20.0", "2016-10-16T17:18:33.000")); // one digit for fractional seconds in start date

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(4UL, chunkInfo._dateRangeCount);

    EXPECT_EQ(2000UL, chunkInfo._dateRangeInfo[0]._startOffset);
    EXPECT_EQ(5000UL, chunkInfo._dateRangeInfo[0]._endOffset);

    EXPECT_EQ(0UL, chunkInfo._dateRangeInfo[1]._startOffset);
    EXPECT_EQ(5000UL, chunkInfo._dateRangeInfo[1]._endOffset);

    EXPECT_EQ(2000UL, chunkInfo._dateRangeInfo[2]._startOffset);
    EXPECT_EQ(4000UL, chunkInfo._dateRangeInfo[2]._endOffset);

    EXPECT_EQ(0UL, chunkInfo._dateRangeInfo[3]._startOffset);
    EXPECT_EQ(3000UL, chunkInfo._dateRangeInfo[3]._endOffset);
}

// DE3689. Make sure that if a date range has end-on-next = true and there is no next range, it is treated as continuing indefinitely.
// A segment starts in one date range and finishes in another, both should be returned.
TEST_F(DateRangeParserTest, dateRangeFinishesInMiddleOfSegment) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2009-07-15T09:00:00Z");
    DurationMs segmentDuration(4000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(778000); // 778 seconds = 12 minutes and 58 seconds. Two seconds before switch to the next date range. Two ranges should apply

    dateRanges->push_back(makeDateRange("1297", "class1", "2009-07-15T09:10:32Z", "", "", 0, true));
    dateRanges->push_back(makeDateRange("1298", "class1", "2009-07-15T09:13:00Z", "", "", 0, true));

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(2UL, chunkInfo._dateRangeCount);

    EXPECT_EQ(0UL, chunkInfo._dateRangeInfo[0]._startOffset);
    EXPECT_EQ(2000UL, chunkInfo._dateRangeInfo[0]._endOffset);

    EXPECT_EQ(2000UL, chunkInfo._dateRangeInfo[1]._startOffset);
    EXPECT_EQ(4000UL, chunkInfo._dateRangeInfo[1]._endOffset);
}

// DE3689. Make sure that if a date range has end-on-next = true and there is no next range, it is treated as continuing indefinitely.
// A segment starts right at the point when a date range switches. Only one date range is returned.
TEST_F(DateRangeParserTest, dateRangeDoesNotFinishInMiddleOfSegment) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2009-07-15T09:00:00Z");
    DurationMs segmentDuration(4000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(632000); // 632 seconds = 10 minutes and 32 seconds, at a point of switching to a new range. Only 1 date range should be returned.

    dateRanges->push_back(makeDateRange("1297", "class1", "2009-07-15T09:10:32Z", "", "", 0, true));
    dateRanges->push_back(makeDateRange("1298", "class1", "2009-07-15T09:13:00Z", "", "", 0, true));

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(1UL, chunkInfo._dateRangeCount);

    EXPECT_EQ(0UL, chunkInfo._dateRangeInfo[0]._startOffset);
    EXPECT_EQ(4000UL, chunkInfo._dateRangeInfo[0]._endOffset);
}

// DE3689. Make sure that if a date range has end-on-next = true and there is no next range, it is treated as continuing indefinitely.
// A segment ends right at the point when a date range switches. Only one date range is returned.
TEST_F(DateRangeParserTest, dateRangeDoesNotFinishInMiddleOfSegment2) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2009-07-15T09:00:00Z");
    DurationMs segmentDuration(4000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(628000); // 628 seconds = 10 minutes and 28 seconds, segment will finish in 4 seconds, right at a point of switching to a new range. Only 1 date range should be returned.

    dateRanges->push_back(makeDateRange("1296", "class1", "2009-07-15T09:03:00Z", "", "", 0, true));
    dateRanges->push_back(makeDateRange("1297", "class1", "2009-07-15T09:10:32Z", "", "", 0, true));

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(1UL, chunkInfo._dateRangeCount);

    EXPECT_EQ(0UL, chunkInfo._dateRangeInfo[0]._startOffset);
    EXPECT_EQ(4000UL, chunkInfo._dateRangeInfo[0]._endOffset);
}

// DE3665. One date range with end-on-next = true. Check that offsets are calculated correctly.
TEST_F(DateRangeParserTest, dateRangeWithEndOnNextAndNoNextDateRange_appliesToWholeSegment) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2009-07-15T09:00:00Z");
    DurationMs segmentDuration(5000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(183000); // 3 minutes and 3 seconds after program date time.

    dateRanges->push_back(makeDateRange("1296", "class1", "2009-07-15T09:03:00Z", "", "", 0, true)); // Date range applies to the whole of the segment

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(1UL, chunkInfo._dateRangeCount);

    EXPECT_EQ(0UL, chunkInfo._dateRangeInfo[0]._startOffset);
    EXPECT_EQ(5000UL, chunkInfo._dateRangeInfo[0]._endOffset);
}

// DE3665. One date range with end-on-next = true. Check that offsets are calculated correctly.
TEST_F(DateRangeParserTest, dateRangeWithEndOnNextAndNoNextDateRange_appliesToPart) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2009-07-15T09:00:00Z");
    DurationMs segmentDuration(5000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(177000); // 2 minutes and 57 seconds after program date time.

    dateRanges->push_back(makeDateRange("1296", "class1", "2009-07-15T09:03:00Z", "", "", 0, true)); // Date range applies to the last 2 seconds of the segment.

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(1UL, chunkInfo._dateRangeCount);

    EXPECT_EQ(3000UL, chunkInfo._dateRangeInfo[0]._startOffset);
    EXPECT_EQ(5000UL, chunkInfo._dateRangeInfo[0]._endOffset);
}

// DE3665. One date range with end-on-next = true. Check that offsets are calculated correctly.
TEST_F(DateRangeParserTest, dateRangeWithEndOnNextAndNoNextDateRange_doesntApply) {
    porting::shared_ptr<DateRangeParser> parser(new DateRangeParser());
    porting::shared_ptr<DateRanges> dateRanges(new DateRanges());

    UtcTimeInstant programDateTime("2009-07-15T09:00:00Z");
    DurationMs segmentDuration(5000);
    porting::shared_ptr<SegmentCount> segmentCounter;
    porting::shared_ptr<DownloadableSegment> segment(new DownloadableSegment(segmentCounter));
    segment->setProgressSinceStartMs(120000); // 2 minutes after program date time.

    dateRanges->push_back(makeDateRange("1296", "class1", "2009-07-15T09:03:00Z", "", "", 0, true)); // Date range starts after the segment ends. Doesn't apply.

    parser->parse(dateRanges, programDateTime, segmentDuration, segment);

    const ABR_CHUNK_INFO chunkInfo = segment->getSegmentInfo();
    EXPECT_EQ(0UL, chunkInfo._dateRangeCount);
}

}
}
#endif

