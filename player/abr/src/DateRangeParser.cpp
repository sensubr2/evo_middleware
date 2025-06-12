/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "DateRangeParser.h"

namespace abr {
namespace m3u8 {

DateRangeParser::DateRangeParser() {
}

void DateRangeParser::parse(porting::shared_ptr<DateRanges> dateRanges,
                            const UtcTimeInstant& programDateTime,
                            const DurationMs segmentDuration,
                            porting::shared_ptr<DownloadableSegment> segment) {

    porting::shared_ptr<DateRanges> filteredRanges = filterDateRanges(dateRanges, programDateTime, segmentDuration, segment->getSegmentInfo()._msFromStart);

    porting::vector<unsigned char> daterangeData;
    porting::vector<ABR_DATE_RANGE_INSTANCE_PARAMS_INFO> tagData;
    porting::vector<ABR_DATE_RANGE_INFO> infoData;
    porting::shared_ptr<HlsTimedMetadata> metadata(new HlsTimedMetadata());

    if (filteredRanges && !filteredRanges->empty()) {
        // For our needs, one of the most memory-efficient ways of storing data is in a vector.
        // First, we need to resize the vector to the right size.
        size_t dataSize = 0;
        size_t tagSize = 0;
        for (DateRanges::iterator rangeIt = filteredRanges->begin();
            rangeIt != filteredRanges->end();
            ++rangeIt) {

            for (DateRangeTag::iterator tagIt = rangeIt->get()->dateRangeTag.begin();
                tagIt != rangeIt->get()->dateRangeTag.end();
                ++tagIt) {

                dataSize += tagIt->first.size();
                dataSize += tagIt->second.size();
                tagSize++;
            }
        }
        daterangeData.resize(dataSize);
        tagData.resize(tagSize);
        infoData.resize(filteredRanges->size());

        // Populate the data vector with actual data first. Save data lengths.
        size_t dataPos = 0;
        size_t tagPos = 0;
        size_t infoPos = 0;

        bool infoPointerSet;
        UtcTimeInstant rangeStartDate;

        for (DateRanges::iterator rangeIt = filteredRanges->begin();
            rangeIt != filteredRanges->end();
            ++rangeIt) {

            infoPointerSet = false;
            infoData[infoPos]._dateRangeParamsCount = 0;

            for (DateRangeTag::iterator tagIt = rangeIt->get()->dateRangeTag.begin();
                tagIt != rangeIt->get()->dateRangeTag.end();
                ++tagIt) {

                ABR_DATE_RANGE_INSTANCE_PARAMS_INFO *param = &tagData[tagPos];

                memcpy(daterangeData.data() + dataPos, &tagIt->first.c_str()[0], tagIt->first.size());
                param->_attrId = &daterangeData[dataPos];
                param->_attrIdLength = tagIt->first.size();
                dataPos += tagIt->first.size();

                memcpy(daterangeData.data() + dataPos, &tagIt->second.c_str()[0], tagIt->second.size());
                param->_attrValue = &daterangeData[dataPos];
                param->_attrValueLength = tagIt->second.size();

                if (tagIt->first.compare("CLASS") == 0) {
                    infoData[infoPos]._classId = &daterangeData[dataPos];
                    infoData[infoPos]._classIdLength = tagIt->second.size();
                } else if (tagIt->first.compare("ID") == 0) {
                    infoData[infoPos]._id = &daterangeData[dataPos];
                    infoData[infoPos]._idLength = tagIt->second.size();
                } else if (tagIt->first.compare("START-DATE") == 0) {
                    rangeStartDate = UtcTimeInstant(tagIt->second);
                }

                dataPos += tagIt->second.size();

                if (!infoPointerSet) {
                    infoData[infoPos]._dateRangeParams = param;
                    infoPointerSet = true;
                }

                tagPos++;
                infoData[infoPos]._dateRangeParamsCount++;
            }

            // Calculate offsets
            porting::uint64_t segmentStartDate = programDateTime() + segment->getSegmentInfo()._msFromStart;
            porting::uint64_t segmentEndDate = segmentStartDate + segmentDuration;
            porting::uint64_t rangeEndDate = 0;

            porting::string idString((char*)(infoData[infoPos]._id), infoData[infoPos]._idLength);
            porting::map<porting::string, porting::uint64_t>::iterator endDateIt = m_endDateMap.find(idString);
            if (endDateIt != m_endDateMap.end()) {
                rangeEndDate = endDateIt->second;
            }

            if (rangeStartDate() > segmentStartDate) {
                infoData[infoPos]._startOffset = static_cast<unsigned long>(rangeStartDate() - segmentStartDate);
            } else {
                infoData[infoPos]._startOffset = 0;
            }

            if (rangeEndDate == 0 || rangeEndDate >= segmentEndDate) {
                infoData[infoPos]._endOffset = static_cast<unsigned long>(segmentDuration);
            } else {
                infoData[infoPos]._endOffset = static_cast<unsigned long>(segmentDuration -(segmentEndDate - rangeEndDate) );
            }

            infoPos++;
        }
    }

    metadata->m_daterangeData.swap(daterangeData);
    metadata->m_tagData.swap(tagData);
    metadata->m_infoData.swap(infoData);
    if (!metadata->m_infoData.empty()) {
        segment->setDateRangeInfo(&metadata->m_infoData[0], metadata->m_infoData.size(), metadata);
    } else {
        segment->setDateRangeInfo(NULL, metadata->m_infoData.size(), metadata);
    }
}

porting::shared_ptr<DateRanges> DateRangeParser::filterDateRanges(porting::shared_ptr<DateRanges> dateRanges,
                                                                  const UtcTimeInstant& programDateTime,
                                                                  const DurationMs segmentDuration,
                                                                  unsigned long msFromStart) {

    porting::shared_ptr<DateRanges> filteredRanges(new DateRanges());

    if (programDateTime.isValid() && dateRanges && !dateRanges->empty()) {
        m_endDateMap.clear();
        porting::uint64_t programStart = programDateTime();
        porting::uint64_t segmentStart = programStart + msFromStart;
        porting::uint64_t segmentEnd = segmentStart + segmentDuration;
        porting::uint64_t dateRangeStart = 0;
        porting::uint64_t dateRangeEnd = 0;
        bool rangeEndCalculated = false;
        porting::string thisId;

        for (DateRanges::iterator rangeIt = dateRanges->begin(); rangeIt != dateRanges->end(); ++rangeIt) {
            thisId = rangeIt->get()->parsedDetails.id;
            dateRangeStart = rangeIt->get()->parsedDetails.startDate();

            if (rangeIt->get()->parsedDetails.endDateSet) {
                dateRangeEnd = rangeIt->get()->parsedDetails.endDate();
                rangeEndCalculated = true;
            } else {
                dateRangeEnd = 0;
                rangeEndCalculated = false;
            }

            if (!rangeEndCalculated) {
                if (rangeIt->get()->parsedDetails.durationSet) {
                    dateRangeEnd = dateRangeStart + rangeIt->get()->parsedDetails.duration;
                    rangeEndCalculated = true;
                }
            }

            if (!rangeEndCalculated) {
                if (rangeIt->get()->parsedDetails.endOnNext) {
                    porting::string thisClass = rangeIt->get()->parsedDetails.className;

                    // Loop through all tags and find one with the same class with earliest START-DATE after the START-DATE of this tag
                    UtcTimeInstant earliest = UtcTimeInstant(static_cast<porting::uint64_t>(0));
                    porting::string otherClass;
                    for (DateRanges::iterator rangeItEarliest = dateRanges->begin();
                        rangeItEarliest != dateRanges->end();
                        ++rangeItEarliest) {

                        otherClass = rangeItEarliest->get()->parsedDetails.className;

                        if (thisClass == otherClass) { // this is the same class
                            if (thisId != rangeItEarliest->get()->parsedDetails.id) { // this is not the same date range
                                UtcTimeInstant utc(rangeItEarliest->get()->parsedDetails.startDate);
                                if (utc > dateRangeStart && (utc < earliest || earliest == 0) ) {
                                    earliest = utc;
                                    rangeEndCalculated = true;
                                }
                            }
                        }
                    }

                    dateRangeEnd = earliest(); // if we could not find another date range with start-time > start-time of this date range, this will be 0
                }
            }

            /*
            From HLS spec:
            A Date Range with neither a DURATION, an END-DATE, or an END-ON-NEXT=YES attribute 
            has an unknown duration, even if it has a PLANNED-DURATION.
            This code treats these cases as if the date range continues indefinitely.
            */
            // Ignore date ranges with unknown duration
            if (dateRangeStart >= segmentEnd || (rangeEndCalculated && dateRangeEnd <= segmentStart)) {
                // ignore
            } else {
                filteredRanges->push_back(*rangeIt);
            }

            // Save end dates for the ranges now, so we do not need to recalculate them
            m_endDateMap.insert(porting::pair<porting::string, porting::uint64_t>(thisId, dateRangeEnd));
        }
    }

    return filteredRanges;
}


} // namespace m3u8
} // namespace abr // LCOV_EXCL_LINE

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
