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
 * $Id: $
 */
#ifndef ASSETTIMELINE_H
#define ASSETTIMELINE_H

#include "AbrCommon.h"

#include "AssetDetailTypes.h"
#include "PairOf.h"
#include "Primitive.h"
#include "StaticPolicy.h"
#include "UtcTimeInstant.h"

namespace legacy_abr {

/**
 * Represents a timeline of an asset and allows conversion between a segments 
 * media sequence number and timeline offsets.
 */
class AssetTimeline : private porting::noncopyable, public Allocatable {
    friend class AssetTimelineTest;
public:
    /// A type to represent a position in the timeline in milliseconds.
    typedef porting::int64_t TimelinePositionMs;

    struct TimelinePositionInfo{
        TimelinePositionInfo() : timelinePositionMs(0) {}
        TimelinePositionInfo& operator=(const TimelinePositionInfo& other) {
            timelinePositionMs  =other.timelinePositionMs;
            utcTimeInstant = other.utcTimeInstant;
            return *this;
        }
        TimelinePositionInfo(TimelinePositionMs tlPms ,UtcTimeInstant tIAEMs)
            : timelinePositionMs(tlPms), utcTimeInstant(tIAEMs) {}

        TimelinePositionMs timelinePositionMs;
        UtcTimeInstant utcTimeInstant;
    };

    /// A reference point on an asset timeline.
    typedef porting::pair<MediaSequenceType, TimelinePositionMs> TimelineReferencePoint;

    /// A type to represent a media sequence number and the offset into the segment in milliseconds.
    typedef porting::pair<MediaSequenceType, DurationMs> MediaSequencePositionResolution;


    /**
     * Create a new asset timeline with a given average segment duration in milliseconds.
     * @param averageSegmentDurationMs The segment duration to assume for assets which 
     */
    explicit AssetTimeline(const DurationMs averageSegmentDurationMs);

    /**
     * Add duration details of the duration of a new segment.
     * @param mediaSequenceNo The media sequence number of the segment being indexed.
     * @param segmentDurationMs The duration of the media segment in milliseconds.
     */
    void add(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs,const UtcTimeInstant segmentStartTime);

    /**
     * Expire details of all media segments up to and including the given media sequence number.
     * @param expiringMediaSequenceNo The media sequence number.
     */
    void expire(const MediaSequenceType expiringMediaSequenceNo);

    /**
     * Resolve the media sequence number for a position in the timeline in milliseconds.
     * If the timeline is empty, the position always resolves to 0,0.
     * @param timelinePositionMs The millisecond position in the timeline.
     * @return A pair containing the media sequence number and the millisecond offset into the segment of the timeline position.
     */
    MediaSequencePositionResolution resolveByTimelinePositionMs(const TimelinePositionMs timelinePositionMs) const;

    /**
     * Resolve the media sequence number for a UTC position in the timeline in milliseconds.
     * If the timeline is empty, the position always resolves to 0,0.
     * @param timelinePositionMs The millisecond position in the timeline.
     * @return A pair containing the media sequence number and the millisecond offset into the segment of the timeline position.
     */
    MediaSequencePositionResolution resolveByUtcTimeInstan(const  UtcTimeInstant timelinePositionMs) const;

    /**
     * Resolve a timeline position in milliseconds based on a media sequence number.
     * If the media sequence number is outside of the declared range then the position will be 
     * estimated based on the relevant boundary position and the estimated segment duration.
     * If the timeline is empty the position will always resolve to 0.
     * @param mediaSequenceNo The media sequence number to resolve.
     * @return The timeline position related to the media sequence number.
     */
    TimelinePositionMs resolveByMediaSequenceNo(const MediaSequenceType mediaSequenceNo) const;

    /**
     * Returns true if the timeline is empty.
     * @return Return if there are zero timeline entries.
     */
    bool isEmpty() const;

    /**
     * Returns the inclusive range of the media sequence numbers.
     * If the timeline is empty, return range 0,0.
     * If a timeline has 3 chunks starting at sequence 2, the timeline sequence
     * range will return pair(2, 4).
     * @return A pair containing the first and last media sequence numbers in the range.
     */
    PairOf<MediaSequenceType> getMediaSequenceRange() const;

    /**
     * Returns the range of the timeline in milliseconds.
     * If the timeline is empty, returns range 0,0.
     * If a timeline has 3 chunks of 2000ms each starting at timeline position 
     * 0, then the query will return pair(0, 6000).
     * @return A pair containing the first and last milliseconds of the timeline.
     */
    PairOf<TimelinePositionMs> getTimelineRange() const;

    /**
     * Returns the range of the timeline in milliseconds.
     * Transform the UTC times start/end in reative position over the close interval
     * returning for getTimelineRange(). YThe return value will be clipped to that range.
     * @param start UTC time for the start.
     * @param end UTC time for the end.
     * @return A pair containing the first and last milliseconds of the timeline.
     */
    PairOf<AssetTimeline::TimelinePositionMs> getTimelineRange(const UtcTimeInstant &start, const UtcTimeInstant &end) const;



    /**
     * @brief getMediaSequenceDurationMs
     * Return the duration in milliseconds of the segment with the provided 
     * media sequence id.
     * If the media sequence number is not found in the timeline, then 0 is
     * returned.
     * @param mediaSequenceNo The media sequence ID to return the duration of.
     * @return The duration of the given media sequence ID, or 0 if not found.
     */
    DurationMs getMediaSequenceDurationMs(const MediaSequenceType mediaSequenceNo) const;

    /**
     * Restore a timeline reference point.
     * @param referencePoint The reference point to restore.
     */
    void restoreReferencePoint(const TimelineReferencePoint &referencePoint);

    /**
     * @brief utcToTimeLine
     *  Convert and UTC time into a TimeLine position. the timeLine needs to have been set up
     *  with the UtcInstant for each segment.
     * @param instant The value to be converted.
     * @return The time line position clipped to the range of the TileLine or 0 if cannot be converted.
     *  It couldnt be cponverted if:
     *      instant is indefinited
     *      The timeLine has no references to the UTC time of the segments.
     */

    AssetTimeline::TimelinePositionMs utcToTimeLine(const UtcTimeInstant& instant)const;

    /**
     * @brief timeLineToUtc
     *  Convert and a relative time position into a UTC tme. the timeLine needs to have been set up
     *  with the UtcInstant for each segment.
     * @param timeLinePositionThe value to be converted.
     * @return The UTC time representing the Time Line position into the TimeLine or indefinite if cannot be converted.
     *  It couldnt be converted if:
     *      The timeLine has no references to the UTC time of the segments.
     */
    UtcTimeInstant timeLineToUtc(const AssetTimeline::TimelinePositionMs& timeLinePosition)const;


private:
    /**
     * An enumeration of the ways in which a media sequence number can be 
     * related to the boundaries of an asset timeline.
     */
    enum BoundaryRelation {
        /// Sequence number has no relation because the timeline is empty.
        TIMELINE_EMPTY,
        /// Sequence number < n - 1, where boundary is n..m.
        BEFORE_TIMELINE_BEGIN,
        /// Sequence number >= n && sequence number <= m, where boundary is n..m.
        INSIDE_BOUNDARY,
        /// Sequence number > m, where boundary is n..m.
        AFTER_TIMELINE_END,
    };

    /// Typedef for functions used to modify the timeline.
    typedef void(AssetTimeline::*TimelineModifier)(const MediaSequenceType, const DurationMs,const UtcTimeInstant);

    /// A type to represent the collection for representing a timeline.
    typedef porting::map<MediaSequenceType, TimelinePositionInfo> Timeline;

    /// A type to represent the handlers for modifying the timeline for each boundary relation.
    typedef porting::map<BoundaryRelation, TimelineModifier> TimelineModifierMap;

    /**
     * Return the relation of a media sequence number relative to the boundary
     * of the start and end media sequence numbers of the current timeline.
     * @param mediaSequenceNo The media sequence number to get the boundary relation for.
     * @return The boundary relation of mediaSequenceNumber relative to the timeline.
     */
    BoundaryRelation getBoundaryRelation(const MediaSequenceType mediaSequenceNo) const;

    /**
     * Add duration details of the duration of a new segment.
     * Pre-conditions: The timeline *must* be empty.
     * Post-conditions: The timeline contains a single media sequence entry starting at timeline 0.
     * @param mediaSequenceNo The media sequence number of the segment being indexed.
     * @param segmentDurationMs The duration of the media segment in milliseconds.
     */
    void addToEmptyTimeline(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime);

    /**
     * Add duration details of the duration of a new segment.
     * Pre-conditions:
     *  - The timeline *must not* be empty.
     *  - The first media sequence in the timeline *must* be > mediaSequenceNo.
     * Post-conditions:
     *  - The timeline begins with the new media sequence number.
     *  - Unannounced timeline entries are replaced with entries using the average segment duration.
     * @param mediaSequenceNo The media sequence number of the segment being indexed.
     * @param segmentDurationMs The duration of the media segment in milliseconds.
     */
    void addBeforeTimelineBegin(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs,const UtcTimeInstant segmentStartTime);

    /**
     * Add duration details of the duration of a new segment.
     * Pre-conditions:
     *  - The timeline *must not* be empty.
     *  - The first media sequence in the timeline *must* be <= mediaSequenceNo.
     *  - The last media sequence in the timeline *must* be >= mediaSequenceNo.
     * Post-conditions:
     *  - The media sequence entry is updated in the timeline.
     *  - The timeline of all entries after the given media sequence added is updated.
     *    sequence entry will be recalculated.
     * @param mediaSequenceNo The media sequence number of the segment being indexed.
     * @param segmentDurationMs The duration of the media segment in milliseconds.
     */
    void addInsideBoundary(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime);

    /**
     * Add duration details of the duration of a new segment.
     * Pre-conditions:
     *  - The timeline *must not* be empty.
     *  - The last media sequence in the timeline *must* be < mediaSequenceNo.
     * Post-conditions:
     *  - The timeline ends with the new media sequence number.
     *  - Unannounced timeline entries are replaced with entries using the average segment duration.
     * @param mediaSequenceNo The media sequence number of the segment being indexed.
     * @param segmentDurationMs The duration of the media segment in milliseconds.
     */
    void addAfterTimelineEnd(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs,const UtcTimeInstant segmentStartTime);

    /**
     * Initializer for m_timelineModifiers.
     * @return Map containing modifiers for each boundary relation.
     */
    static TimelineModifierMap initializeTimelineModifiers();

    /// Storage for the timeline in milliseconds.
    Timeline m_timeline;

    /// The duration of the last media sequence segment in the timeline.
    Primitive<DurationMs> m_lastTimelineSegmentDurationMs;

    /// The average duration of a segment duration in milliseconds.
    DurationMs m_averageSegmentDurationMs;

    /// A map of modifiers for the timeline.
    static Static<TimelineModifierMap, ABR_STATIC_POLICY> m_timelineModifiers;

    struct TimeLinePositionMsComparator{
        TimeLinePositionMsComparator(const TimelinePositionMs timelinePositionMs):m_timelinePositionMs(timelinePositionMs){}
        inline bool operator()(const  porting::pair<MediaSequenceType, TimelinePositionInfo> & ref){
            return ref.second.timelinePositionMs>m_timelinePositionMs;
        }
        TimelinePositionMs m_timelinePositionMs;
    };

    struct UtcTimeInstanComparator{
        UtcTimeInstanComparator(const UtcTimeInstant utcTimeInstant):m_utcTimeInstant(utcTimeInstant){}
        inline bool operator()(const  porting::pair<MediaSequenceType, TimelinePositionInfo> & ref){
            return ref.second.utcTimeInstant > m_utcTimeInstant;
        }
        UtcTimeInstant m_utcTimeInstant;
    };

    struct InfoGetterTimeLinePositionMs{
        inline TimelinePositionMs operator()(Timeline::const_iterator info)const{
            return info->second.timelinePositionMs;
        }
    };

    struct InfoGetterUtcTimeInstan{
        inline UtcTimeInstant operator()(Timeline::const_iterator info) const{
            return info->second.utcTimeInstant;
        }
    };


    template <typename InfoGetter,typename InfoComparator,typename TimeLineInfoType>
    Timeline::const_iterator resolveByTimeLineInfo(const InfoGetter& infoGetter, const  TimeLineInfoType timelinePositionMs) const {
        // Get iterator to the first and last entries.
        if (!m_timeline.empty()) {
            Timeline::const_iterator searchStart = m_timeline.begin();
            Timeline::const_iterator searchEnd   = m_timeline.end();
            --searchEnd;
            if (searchStart!=searchEnd){
                if (infoGetter(searchStart) >= timelinePositionMs) {
                    // Entry falls on or before the beginning of the timeline.
                    searchEnd = searchStart;
                } else if (infoGetter(searchEnd) <= timelinePositionMs) {
                    // Entry falls on or after the end of the timeline.
                     searchStart = searchEnd;
                } else if (searchEnd->first == searchStart->first + 1) {
                    // If the end sequence number is one more from the start window, then it must be in segment searchStart.
                    searchEnd = searchStart;
                } else {
                    Timeline::const_iterator pos = porting::find_if(m_timeline.begin(),m_timeline.end(),InfoComparator(timelinePositionMs));
                    searchStart = --pos;
                }
            }
            return searchStart;
        }
        else{
            return m_timeline.end();
        }
    }
};

} // namespace legacy_abr

#endif // #ifdef ASSETTIMELINE
