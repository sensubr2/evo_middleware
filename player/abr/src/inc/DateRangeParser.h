/*
 * Copyright (c) Synamedia. All rights reserved
 */
 

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#ifndef DATERANGEPARSER_H
#define DATERANGEPARSER_H

#include "UtcTimeInstant.h"
#include "DownloadableSegment.h"

namespace abr {
namespace m3u8 {

// Structures to hold information about data ranges from an HLS playlist
typedef porting::map<porting::string, porting::string> DateRangeTag;

// Struct to save values after date range parsing
struct ParsedDateRange {
    porting::string id;
    porting::string className;
    UtcTimeInstant startDate;
    Primitive<bool, false> endDateSet;
    UtcTimeInstant endDate;
    Primitive<bool, false> durationSet;
    DurationMs duration;
    Primitive <bool, false> endOnNext;
};

struct DateRange {
    DateRangeTag dateRangeTag;
    ParsedDateRange parsedDetails;
};

typedef porting::vector<porting::shared_ptr<DateRange> > DateRanges;

/**
 * A class for parsing date ranges from an HLS playlist.
 */
class DateRangeParser : public Allocatable {
public:

    /**
     * Constructor.
     */
    DateRangeParser();

    /**
     * Parse date ranges and populate segment info with applicable date ranges.
     * @param dateRanges All date ranges from a playlist.
     * @param programDateTime Program date time.
     * @param segmentDuration The duration of the segment.
     * @param[out] segment A pointer to the segment for setting up segment info.
     */
    void parse(porting::shared_ptr<DateRanges> dateRanges,
               const UtcTimeInstant& programDateTime,
               const DurationMs segmentDuration,
               porting::shared_ptr<DownloadableSegment> segment);

    /**
     * Choose the date ranges that are applicatble to the given segment.
     * @param dateRanges All date ranges in the playlist.
     * @param programDateTime Program date time.
     * @param segmentDuration The duration of the segment.
     * @param msFromStart Segment offset from the program date time.
     * @return A collection of date ranges that are applicable to the given segment.
     */
    porting::shared_ptr<DateRanges> filterDateRanges(porting::shared_ptr<DateRanges> dateRanges,
                                                     const UtcTimeInstant& programDateTime,
                                                     const DurationMs segmentDuration,
                                                     unsigned long msFromStart);

private:
    // A map for storing end dates of date ranges. The map is populated during filtering and then used for populating segment info.
    porting::map<porting::string, porting::uint64_t> m_endDateMap;
};

/**
 * Structure for storing date range data.
 */
struct HlsTimedMetadata : public MetadataBase {
    // A vector for data storage. Segment info will be pointing to the data in this vector.
    porting::vector<unsigned char> m_daterangeData;
    porting::vector<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO> m_tagData;
    porting::vector<ABR_DATE_RANGE_INFO> m_infoData;
};

} // namespace m3u8
} // namespace abr

#endif // #ifndef DATERANGEPARSER_H

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
