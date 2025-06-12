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
#include "AssetTimeline.h"

namespace legacy_abr {

AssetTimeline::TimelineModifierMap AssetTimeline::initializeTimelineModifiers() {
    return 
        porting::map_list_of<BoundaryRelation, TimelineModifier>
            (TIMELINE_EMPTY, &AssetTimeline::addToEmptyTimeline)
            (BEFORE_TIMELINE_BEGIN, &AssetTimeline::addBeforeTimelineBegin)
            (INSIDE_BOUNDARY, &AssetTimeline::addInsideBoundary)
            (AFTER_TIMELINE_END, &AssetTimeline::addAfterTimelineEnd);
}

Static<AssetTimeline::TimelineModifierMap, ABR_STATIC_POLICY> AssetTimeline::m_timelineModifiers(&AssetTimeline::initializeTimelineModifiers);

AssetTimeline::AssetTimeline(const DurationMs averageSegmentDurationMs) : m_averageSegmentDurationMs(averageSegmentDurationMs) {
}

AssetTimeline::BoundaryRelation AssetTimeline::getBoundaryRelation(const MediaSequenceType mediaSequenceNo) const {
    BoundaryRelation boundaryRelation = TIMELINE_EMPTY;

    if (!m_timeline.empty()) {
        const MediaSequenceType startDelta = mediaSequenceNo - m_timeline.begin()->first;
        const MediaSequenceType endDelta = mediaSequenceNo - m_timeline.rbegin()->first;

        if (startDelta < 0) {
            boundaryRelation = BEFORE_TIMELINE_BEGIN;
        } else if (endDelta > 0) {
            boundaryRelation = AFTER_TIMELINE_END;
        } else {
            boundaryRelation = INSIDE_BOUNDARY;
        }
    }

    return boundaryRelation;
}

void AssetTimeline::add(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime) {
    (this->*(static_cast<TimelineModifierMap &>(m_timelineModifiers)[getBoundaryRelation(mediaSequenceNo)]))(mediaSequenceNo, segmentDurationMs,segmentStartTime);
}

void AssetTimeline::addToEmptyTimeline(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs,const UtcTimeInstant segmentStartTime) {
    //
    // No entries.  Add the first timeline entry starting at time 0.
    //
    m_timeline[mediaSequenceNo].timelinePositionMs = 0;
    m_timeline[mediaSequenceNo].utcTimeInstant = segmentStartTime;
    m_lastTimelineSegmentDurationMs = segmentDurationMs;
}

void AssetTimeline::addBeforeTimelineBegin(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime) {
    //
    // The current entry is at least 2 before the current first entry in the timeline.
    //
    for (
        MediaSequenceType sequenceCounter = m_timeline.begin()->first - 1;
        sequenceCounter > mediaSequenceNo;
        --sequenceCounter) {
        // Add the missing entries using the average segment duration to formulate a timeline.s
        TimelinePositionInfo info = m_timeline.begin()->second;
        bool utcIsValid = info.utcTimeInstant.isValid();
        m_timeline.insert(porting::make_pair(sequenceCounter,
                                             TimelinePositionInfo(static_cast<TimelinePositionMs>(info.timelinePositionMs - m_averageSegmentDurationMs),
                                                                  static_cast<UtcTimeInstant>((utcIsValid ? info.utcTimeInstant - m_averageSegmentDurationMs :
                                                                                                            UtcTimeInstant())))));
    }
    TimelinePositionInfo info = m_timeline.begin()->second;
    bool utcIsValid = info.utcTimeInstant.isValid();
    // Add the current entry using the media sequence number and segment duration.
    m_timeline.insert(porting::make_pair(mediaSequenceNo,
                                         TimelinePositionInfo(static_cast<TimelinePositionMs>(info.timelinePositionMs - segmentDurationMs),
                                                              static_cast<UtcTimeInstant>((utcIsValid ? info.utcTimeInstant - segmentDurationMs : UtcTimeInstant())))));

}

void AssetTimeline::addInsideBoundary(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs,const UtcTimeInstant segmentStartTime) {
    //
    // The current entry is somewhere within the existing timeline.
    //
    Timeline::iterator i = m_timeline.find(mediaSequenceNo);
    Timeline::iterator next = i;
    ++next;
    
    if(next != m_timeline.end()) {
        const DurationMs duration = static_cast<DurationMs>(next->second.timelinePositionMs - i->second.timelinePositionMs);
        // Only recalculate the timeline if it differs from the original duration.
        if (duration != segmentDurationMs) {
            const DurationMs timelineDelta = segmentDurationMs - duration;
            // update offsets after the current position to account for the changed duration
            while (next != m_timeline.end()) {
                next->second.timelinePositionMs += timelineDelta;
                if (next->second.utcTimeInstant.isValid()) {
                    next->second.utcTimeInstant += timelineDelta;
                }
                ++next;
            }
        }
    } else {
        // the last entry is stored differently
        if (m_lastTimelineSegmentDurationMs != segmentDurationMs) {
            // Only recalculate the timeline if it differs from the original duration.
            m_lastTimelineSegmentDurationMs = segmentDurationMs;
        }
    }
}

void AssetTimeline::addAfterTimelineEnd(const MediaSequenceType mediaSequenceNo, const DurationMs segmentDurationMs, const UtcTimeInstant segmentStartTime) {
    //
    // The current entry is at least 2 after the current first entry in the timeline.
    //
    for (MediaSequenceType sequenceCounter = m_timeline.rbegin()->first + 1;
        sequenceCounter <= mediaSequenceNo;
        ++sequenceCounter) {

        TimelinePositionInfo info = m_timeline.rbegin()->second;
        bool utcIsValid = info.utcTimeInstant.isValid();
        m_timeline.insert(porting::make_pair(sequenceCounter,
                                             TimelinePositionInfo(static_cast<TimelinePositionMs>(info.timelinePositionMs + m_lastTimelineSegmentDurationMs),
                                                                  static_cast<UtcTimeInstant>((utcIsValid ? info.utcTimeInstant + m_lastTimelineSegmentDurationMs :
                                                                                                            UtcTimeInstant())))));
        m_lastTimelineSegmentDurationMs = m_averageSegmentDurationMs;
    }

    m_lastTimelineSegmentDurationMs = segmentDurationMs;
}

void AssetTimeline::expire(const MediaSequenceType expiringMediaSequenceNo) {
    while (!m_timeline.empty() && m_timeline.begin()->first <= expiringMediaSequenceNo) {
        m_timeline.eraseBadly(m_timeline.begin());
    }
}


AssetTimeline::MediaSequencePositionResolution AssetTimeline::resolveByTimelinePositionMs(const TimelinePositionMs timelinePositionMs) const {

    MediaSequencePositionResolution response(0, 0);
    Timeline::const_iterator pos = resolveByTimeLineInfo<InfoGetterTimeLinePositionMs,TimeLinePositionMsComparator,TimelinePositionMs>(InfoGetterTimeLinePositionMs(),timelinePositionMs);
    if (pos != m_timeline.end()){
        response = MediaSequencePositionResolution(pos->first, static_cast<MediaSequencePositionResolution::second_type>(timelinePositionMs - pos->second.timelinePositionMs));
    }
    return response;
}

AssetTimeline::MediaSequencePositionResolution AssetTimeline::resolveByUtcTimeInstan(const  UtcTimeInstant timelinePositionMs) const{

    MediaSequencePositionResolution response(0, 0);
    Timeline::const_iterator pos =  resolveByTimeLineInfo<InfoGetterUtcTimeInstan,UtcTimeInstanComparator,UtcTimeInstant>(InfoGetterUtcTimeInstan(),timelinePositionMs);
    if (pos != m_timeline.end()){
        response = MediaSequencePositionResolution(pos->first, static_cast<MediaSequencePositionResolution::second_type>( (timelinePositionMs - pos->second.utcTimeInstant)()));
    }
    return response;
}


AssetTimeline::TimelinePositionMs AssetTimeline::resolveByMediaSequenceNo(const MediaSequenceType mediaSequenceNo) const {
    TimelinePositionMs response = 0;

    if (!m_timeline.empty()) {
        Timeline::const_iterator timelineEntry = m_timeline.find(mediaSequenceNo);

        if (timelineEntry != m_timeline.end()) {
            response = timelineEntry->second.timelinePositionMs;
        // Check if it was before the timeline.
        } else if (m_timeline.begin()->first > mediaSequenceNo) {
            response = m_timeline.begin()->second.timelinePositionMs - (m_timeline.begin()->first - mediaSequenceNo) * m_averageSegmentDurationMs;
        // Must be after the end of the timeline.
        } else {
            response = m_timeline.rbegin()->second.timelinePositionMs + m_lastTimelineSegmentDurationMs + (mediaSequenceNo - m_timeline.rbegin()->first - 1) * m_averageSegmentDurationMs;
        }
    }

    return response;
}


DurationMs AssetTimeline::getMediaSequenceDurationMs(const MediaSequenceType mediaSequenceNo) const {
    Timeline::const_iterator timelineEntry = m_timeline.find(mediaSequenceNo);

    DurationMs segmentDurationMs = 0;
    if (timelineEntry != m_timeline.end()) {
        Timeline::const_iterator nextEntry = timelineEntry;
        ++nextEntry;

        if (nextEntry == m_timeline.end()) {
            segmentDurationMs = m_lastTimelineSegmentDurationMs;
        } else {
            segmentDurationMs = static_cast<DurationMs>(nextEntry->second.timelinePositionMs - timelineEntry->second.timelinePositionMs);
        }
    }

    return segmentDurationMs;
}

bool AssetTimeline::isEmpty() const {
    return m_timeline.empty();
}

PairOf<MediaSequenceType> AssetTimeline::getMediaSequenceRange() const {
    PairOf<MediaSequenceType> range(0, 0);

    if (!m_timeline.empty()) {
        range = PairOf<MediaSequenceType>(m_timeline.begin()->first, m_timeline.rbegin()->first);
    }

    return range;
}

PairOf<AssetTimeline::TimelinePositionMs> AssetTimeline::getTimelineRange() const {
    PairOf<TimelinePositionMs> range(0, 0);

    if (!m_timeline.empty()) {
        range = PairOf<TimelinePositionMs>(m_timeline.begin()->second.timelinePositionMs, m_timeline.rbegin()->second.timelinePositionMs);
    }

    return range;
}


AssetTimeline::TimelinePositionMs AssetTimeline::utcToTimeLine(const UtcTimeInstant& instant) const{
    AssetTimeline::TimelinePositionMs ret = 0;
    Timeline::const_iterator pos =  resolveByTimeLineInfo<InfoGetterUtcTimeInstan,UtcTimeInstanComparator,UtcTimeInstant>(InfoGetterUtcTimeInstan(),instant);
    if (pos != m_timeline.end()){
        Timeline::const_iterator pos2 = pos;
        if (pos->second.utcTimeInstant>instant){
            ret = (instant - pos->second.utcTimeInstant)();
        } else if (++pos2 == m_timeline.end()) {
             ret = pos->second.timelinePositionMs + (instant - pos->second.utcTimeInstant)();
        } else {
            Timeline::const_iterator begin = m_timeline.begin();
            // defensive check agaist bad values
            // if we have advance in time and some of the segment went off, we have to substract its duration
            if (begin->second.timelinePositionMs > 0) {
                ret = pos->second.timelinePositionMs - begin->second.timelinePositionMs;
            } else {
                ret = pos->second.timelinePositionMs;
            }
        }
    }
    return ret;
}


UtcTimeInstant AssetTimeline::timeLineToUtc(const AssetTimeline::TimelinePositionMs& timeLinePosition)const{
    UtcTimeInstant ret;
    Timeline::const_iterator pos = resolveByTimeLineInfo<InfoGetterTimeLinePositionMs,TimeLinePositionMsComparator,TimelinePositionMs>(InfoGetterTimeLinePositionMs(),timeLinePosition);
    if (pos != m_timeline.end()){
        ret = pos->second.utcTimeInstant;
    }
    return ret;
}


PairOf<AssetTimeline::TimelinePositionMs> AssetTimeline::getTimelineRange(const UtcTimeInstant& start,const UtcTimeInstant& end) const {
    PairOf<TimelinePositionMs> range(0, 0);

    if (!m_timeline.empty()) {
        Timeline::const_iterator beginIt = m_timeline.begin();
        Timeline::const_iterator endIt = m_timeline.end();
        --endIt;
        Timeline::const_iterator pos = m_timeline.end();

        if (start >=beginIt->second.utcTimeInstant && start.isValid() && beginIt->second.utcTimeInstant.isValid() &&
                (pos = resolveByTimeLineInfo<InfoGetterUtcTimeInstan,UtcTimeInstanComparator,UtcTimeInstant>(InfoGetterUtcTimeInstan(),start)) != m_timeline.end()){
            range.first = pos->second.timelinePositionMs;
        }else{
            range.first = beginIt->second.timelinePositionMs;
        }

        if (end <=endIt->second.utcTimeInstant && end.isValid() && endIt->second.utcTimeInstant.isValid() &&
                (pos = resolveByTimeLineInfo<InfoGetterUtcTimeInstan,UtcTimeInstanComparator,UtcTimeInstant>(InfoGetterUtcTimeInstan(),end)) !=  m_timeline.end()){
            range.second = pos->second.timelinePositionMs;
        }else{
            range.second = endIt->second.timelinePositionMs;
        }
    }

    return range;
}


void AssetTimeline::restoreReferencePoint(const TimelineReferencePoint &referencePoint) {
    Timeline::const_iterator iRefPoint = m_timeline.find(referencePoint.first);

    TimelinePositionMs timelineOffset = referencePoint.second;
    if (iRefPoint != m_timeline.end()) {
        timelineOffset -= iRefPoint->second.timelinePositionMs;
    }

    if (timelineOffset) {
        for (Timeline::iterator i = m_timeline.begin(); i != m_timeline.end(); ++i) {
            i->second.timelinePositionMs += timelineOffset;
        }
    }
}

} // namespace legacy_abr
