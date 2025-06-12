/*
 * Copyright (c) 2013: NDS Limited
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
#ifndef DASHSEGMENTINFO_H
#define DASHSEGMENTINFO_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "DashConstants.h"
#include "ByteRangeUri.h"

namespace abr {

// Forward declarations in the porting namespace
namespace porting {
    class XMLNode;
}

namespace dash {

// Forward declarations
class DashPeriod;

/**
 * A structure to hold segment request info
 */
struct SegmentRequestInfo : public NotAllocatable {
    /// The baseURL to be applied to any relative URLs used in the segment information
    porting::string baseUrl;
    /// The ID of the containing Representation (if there is one)
    porting::string representationID;
    porting::string codecs;
    /// The index of the segment
    Primitive<unsigned int> segmentIndex;
    /// The seek position of the segment
    Primitive<porting::uint64_t> seekPosition;
    /// The bandwidth of the containing Representation
    Primitive<porting::uint64_t> bandwidth;
    /// The byterange start value to be used when requesting segment data
    Primitive<porting::uint64_t> byteRangeOffset;
    /// The byterange length value to be used when requesting segment data
    Primitive<porting::uint64_t> byteRangeLength;
};

/**
 * DashSegmentInfo serves as a base class from which classes representing
 * the different DASH segment information types (SegmentBase, SegmentList & SegmentTemplate)
 * can be inherited.
 */
class DashSegmentInfo : public Allocatable {

public:

    /**
     * Constructor
     * @param period The owning Period
     * @param node The xml node containing the segment information
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     */
    DashSegmentInfo(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo>& parentSegmentInfo);

    /**
     * Virtual destructor
     */
    virtual ~DashSegmentInfo() {}

    /// Enum used to specify the various segment information types
    enum SegmentInfoType
    {
        SEGMENT_INFO_NONE,
        SEGMENT_INFO_BASE,
        SEGMENT_INFO_LIST,
        SEGMENT_INFO_TEMPLATE
    };

    /// Enum used to specify the various segment info items that can be queried for
    enum SegmentInfoItem
    {
        SEGMENT_INFO_AVERAGE_DURATION,
        SEGMENT_INFO_START_NUMBER,
        SEGMENT_INFO_SEGMENT_COUNT,
        SEGMENT_INFO_TIMESCALE,
        SEGMENT_INFO_PRESENTATION_TIME_OFFSET,
        SEGMENT_INFO_SEGMENT_COUNT_UNALIGNED
    };

    // Basic meta info about a segment. The meaning of it will depend on the use.
    // As of writing this its extended to TimelineS (to carry info in <SegmentTimeline> and as a
    // return type for an api which can be used slightly better way if time and duration is needed
    // at same time.
    class TimeAndDuration {
    public:
        /// The value of the segmentURL@t attribute (stored in constants::m_durationTimescale units)
        Primitive<porting::uint64_t> time;

        /// The value of the segmentURL@d attribute (stored in constants::m_durationTimescale units)
        Primitive<porting::uint64_t> duration;

        /// Indicates if the the entry corresponds to an entry in the
        /// MPD and not a filler added to deal with discontinuities.
        Primitive<bool, true> valid;

        TimeAndDuration(): time(0), duration(0), valid(true) {}
        TimeAndDuration(porting::uint64_t _time, porting::uint64_t _duration, bool _valid=true)
            : time(_time), duration(_duration), valid(_valid) {}
    };

    /**
     * A factory method to create the correct type of SegmentInfo
     * @param period The owning period
     * @param node An xml node containing the segnment information
     * @param parentSegmentInfo The SegmentInfo instance (if any) that the new SegmentInfo inherits from
     * @param isSegmentInfoAvailable  Is segment information is seen on current or parent level.
     * @return pointer to a SegmentInfo object
     */
    static porting::shared_ptr<DashSegmentInfo> factory(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo>& parentSegmentInfo, bool isSegmentInfoAvailable);

    /**
     * See if there is any data from the tbdSegInfo 'to be dead segmentInfo' that we will want to keep
     * @param[in] tbdSegInfo The equivilant SegmentInfo that will soon me replaced
     */
    void align(porting::shared_ptr<DashSegmentInfo> tbdSegInfo);

     /**
     * Return the type of this SegmentInfo object
     * @return The segmentInfo type
     */
    virtual SegmentInfoType getType() const;

    /**
     * Generic function to locate one of the segment info variables by querying this level, then higher levels
     * @param itemType The required item type
     * @return The value of the requested item
     */
    porting::uint64_t getSegmentInfoItem(const SegmentInfoItem itemType) const;

    /**
     * Return the parentSegmentInfo object
     * This corresponds to the SegmentInfo (if any) that has been defined higher up the DASH xml tree
     * @return the parent SegmentInfo object
     */
    const porting::shared_ptr<DashSegmentInfo> getParentSegmentInfo() const;

    /**
     * Get the segmentID corresponding to the specified seek position (the segment in which the seek position occurs)
     * @param seekPosMs The seek position we want to get to in milliseconds
     * @return The index of the corresponding segment (index starts at zero)
     */
    unsigned long getSegmentIndexForSeekPosition(const porting::uint64_t &seekPosMs) const;

    /**
     * Get the duration from the start of the period to the specified segment
     * @param segmentIndex The index of the segment in question (index starts at zero)
     * @return The duration (in milliseconds)
     */
    porting::uint64_t getDurationUntilSegmentIndex(const unsigned int segmentIndex) const;

    /*
     * @brief Collect segment duration values for given range.
     * @param Ref. to vector of duration values.
     * @return Number of segment duration values added to durations..
     */
    size_t getDurationOfSegmentRange(const unsigned long start, const unsigned long end, porting::vector<DurationMs> &durations) const;
    /**
     * Get the duration of the specified segment (or zero if no timeline available)
     * @param segmentIndex The index of the segment in question
     * @return The duration (in milliseconds)
     */
    porting::uint64_t getDurationOfSegmentIndex(const unsigned int segmentIndex) const;

    /**
     * Get the presentation time for the specified segment (based on average duration if no timeline available)
     * @param segmentIndex The index of the segment in question
     * @return The presentation time (in constants::m_durationTimescale units)
     */
    porting::uint64_t getTimeOfSegmentIndex(const unsigned int segmentIndex) const;

    /**
     * Get a combined unit of metadata with segment presentation time, duration along with an duration value which
     * has been adjusted for long term average.
     * @param segmentIndex index of the segment being queried about.
     * @returns pair (TimeAndDuration, adjustedDuration in ms). The TimeAndDuration is a basic segment metrics structure
     *          carrying mpd time, duration and a validity indicator for the segment being queried about. The adjusted
     *          duration is the duration of the segment compensated for precision error from time-scale to ms so that
     *          the longterm average (or sum in a way) does not accumulate erors.
     * @see DashCommon::convertTimescaleToMsWithErrorDiffusion
     */
    porting::pair<TimeAndDuration, porting::uint64_t> getTimeAndDurationOfSegmentIndex(const unsigned int segmentIndex) const; 

    /**
     * Get the presentation time for the specified segment (based on average duration if no timeline available)
     * @param segmentIndex The index of the segment in question.
     * @param offsetTimescale Additional offset in timescale units to returned time value.
     *        This can be used to incorporate period start time
     * @return The presentation time (in constants::m_durationTimescale units)
     */
    porting::uint64_t getPresentationTimeOfSegmentIndex(const unsigned int segmentIndex, const porting::int64_t offsetTimescale, const bool offsetByStartNumber) const;

    /**
     * Checks the Segment time line info available or not
     * @return true or false
     */
    bool isTimelineAvailable() const;

    /**
     * Generate a URI for an asset given some details
     * @param segmentRequestInfo Contains information about the required segment
     * @param valid Depending on Segment reference types in cases where its possible for the MPD
     *        to not provide a segment reference and the processing has added a filler segment to deal with the gap,
     *        valid would be set to true. Currently makes sense only to "Segment Template with segment timeline" (a.k.a
     *        explicit addressing). For average segment duration based signalling it would always be true. For Segment
     *        base and segment list it would indicate if the URI could be generated successfully.
     * @return The URI of the asset to be retrieved
     */
    virtual ByteRangeUri generateURI(const SegmentRequestInfo &segmentRequestInfo, bool &valid) const = 0;

    /**
     * Generate a URI for the Initialization segment given details
     * @param segmentRequestInfo Contains information about the required segment
     * @return The Dash Initialization Segment URI
     */
    virtual ByteRangeUri generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const = 0;

    /**
     * Generate a URI to download the index box (sidx)
     * @param segmentRequestInfo Contains information about the required segment
     * @return The URI of the asset to be retrived
     */
    virtual ByteRangeUri generateIndexURI(const SegmentRequestInfo &segmentRequestInfo) const = 0;

    /**
     * Deliver index segment
     * @param[in] indexSement The raw bytes containing segment index
     */
    virtual bool setIndexSegment(porting::shared_ptr<porting::vector<char> > indexSegment) = 0;
    /**
     * Check if index segment is ready. DashSegmentList and DashSegmentTemplate must always return true.
     * @return True if There is no need to get an external index segment
     */
    virtual bool isIndexSegmentReady() const = 0;

    /**
     * @return true if it is valid
     */
    virtual bool isValid() const = 0;

    /**
     * Accessor for the period associated with the segment.
     */
    const DashPeriod* getPeriod() const { return m_period; }

    /**
     * Accessor for m_calculatedPeriodDurationMs (sum of segment durations) for this segment info.
     */
    const uint64_t getCalculatedPeriodDurationMs() { return m_calculatedPeriodDurationMs; }

    /**
     * Function to update the m_segmentCount and m_segmentCountUnaligned from a higher level, like DashPeriod
     * where a view across all the adaptation set is possible.
     * @param overrideCount Value to set m_segmentCountUnaligned and m_segmentCount to.
     */
    void overrideSegmentCount(porting::uint64_t overrideCount);
protected:

    /**
     * Friend class and constructor for unit testing
     */
    friend class DashSegmentTemplateTest;
    DashSegmentInfo() : m_period(0) {}

    // A structure to hold S elements
    struct TimelineS : public TimeAndDuration
    {
        /// The value of the segmentURL@r attribute
        Primitive<int> repeat;

        TimelineS() {}

        TimelineS(porting::uint64_t _time, porting::uint64_t _duration, int _repeat, bool _valid = true)
            : repeat(_repeat) { time = _time; duration = _duration; valid = _valid; }
    };

    /**
     * Locate a timeline structure by querying this level, then higher levels
     * @return A reference to the timeline structure
     */
    const porting::vector<TimelineS> &getTimeline() const;

    /**
     * @returns timescale
     */
    uint64_t getTimescale() const;
    /**
     * @returns segment count
     */
    uint64_t getSegmentCount() const;
    /**
     * Allow derived classes to set the timeline vector
     * The vector will be swapped instead of being copied(for performance)
     * @timeLineSList vector of timelineS
     */
    void swapTimeLine(porting::vector<TimelineS>& timeLineSList);
    /**
     * Allow derived classes to set the timescale
     * @timescale The timescale
     */
    void setTimescale(const unsigned int timescale);
    /**
     * Allow derived classes to set the segment count
     * @segmentCount The segment count
     */
    void setSegmentCount(const unsigned int segmentCount);
    /**
     * @returns presentation time offset
     */
    uint64_t getPresentationTimeOffset() const;

private:

    /// Static value to indicate an unspecified SegmentInfo item
    static const porting::uint64_t UnspecifiedItem = 0xffffffffffffffffLL;

    /// A map of default values for SegmentInfo items
    static abr::porting::map<SegmentInfoItem, porting::uint64_t> m_defaultValues;

    /// My parent SegmentInfo object
    const porting::shared_ptr<DashSegmentInfo> m_parentSegmentInfo;

    /// My parent period
    DashPeriod *const m_period;

    /// The value of SegmentBase@duration - (stored in constants::m_durationTimescale units)
    Primitive<porting::uint64_t, UnspecifiedItem> m_averageSegmentDuration;

    /// The value of SegmentBase@startNumber
    Primitive<porting::uint64_t, UnspecifiedItem> m_startNumber;

    /// The value of SegmentBase@timescale
    Primitive<porting::uint64_t, UnspecifiedItem> m_timescale;

    /// The number of segments in this context
    Primitive<porting::uint64_t, UnspecifiedItem> m_segmentCount;

    /// The number of segments in this context without the alignment applied.
    Primitive<porting::uint64_t, UnspecifiedItem> m_segmentCountUnaligned;

    /// The value of SegmentBase@presentationTimeOffset
    Primitive<porting::uint64_t, 0> m_presentationTimeOffset;

    Primitive<porting::int64_t, 0x7FFFFFFFFFFFFLL> m_availabilityCutOff;;

    Primitive<porting::int64_t, 0> m_timelineTimeBase;

    /// A vector of all timeline elements
    porting::vector<TimelineS> m_timeline;

    /// In segment time-line (and TODO: SegmentList) based SegmentInfo items
    /// this should hold sum of segment duration values (when deterministic), 0
    /// otherwise.
    Primitive<uint64_t, 0> m_calculatedPeriodDurationMs;
};

class GhostRepresentation;

/**
 * A ghost SegmentInfo not linked to any existing DashMPD
 * Just preserves the segment count
 */
class GhostSegmentInfo : public Allocatable
{
    friend class GhostRepresentation;
public:
    GhostSegmentInfo() {}

    /**
     * @returns the number of segments
     */
    unsigned int getSegmentCount() const {
        if(m_segmentCount.isDefault()) {
            return 0;
        } else {
            return static_cast<unsigned int>(m_segmentCount);
        }
    }
private:
    /// Static value to indicate an unspecified SegmentInfo item
    static const porting::uint64_t UnspecifiedItem = 0xffffffffffffffffLL;

    /// The value of SegmentBase@duration - (stored in constants::m_durationTimescale units)
    Primitive<porting::uint64_t, UnspecifiedItem> m_averageSegmentDuration;

    /// The value of SegmentBase@startNumber
    Primitive<porting::uint64_t, UnspecifiedItem> m_startNumber;

    /// The value of SegmentBase@timescale
    Primitive<porting::uint64_t, UnspecifiedItem> m_timescale;

    /// The number of segments in this context
    Primitive<porting::uint64_t, UnspecifiedItem> m_segmentCount;

    /// The value of SegmentBase@presentationTimeOffset
    Primitive<porting::uint64_t, UnspecifiedItem> m_presentationTimeOffset;
};

} // namespace dash

} // namespace abr

#endif
