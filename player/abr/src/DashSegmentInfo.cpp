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

#include "UtcTimeInstant.h"

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include <stdlib.h>

#include "DashSegmentInfo.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "DashSegmentList.h"
#include "DashSegmentTemplate.h"
#include "DashSegmentBase.h"
#include "DashSegmentDefault.h"
#include "PortableObjectsXML.h"

#include <sstream>

namespace abr {

namespace dash {

/// Setup the map of default values for various SegmentInfo attributes
porting::map<DashSegmentInfo::SegmentInfoItem, porting::uint64_t> DashSegmentInfo::m_defaultValues =
    porting::map_list_of<DashSegmentInfo::SegmentInfoItem, porting::uint64_t>
        (DashSegmentInfo::SEGMENT_INFO_AVERAGE_DURATION, 0)
        (DashSegmentInfo::SEGMENT_INFO_START_NUMBER, 1)
        (DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT, 0)
        (DashSegmentInfo::SEGMENT_INFO_TIMESCALE, 1)
        (DashSegmentInfo::SEGMENT_INFO_PRESENTATION_TIME_OFFSET, 0)
        (DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT_UNALIGNED, 0);


porting::shared_ptr<DashSegmentInfo> DashSegmentInfo::factory(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo>& parentSegmentInfo, bool hasSegmentInfo) {

    // Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;

    // Create a SegmentTemplate object if we can find a SegmentTemplate node
    porting::XMLNode nodeSegment = node.findChild(constants::nodeNameSegmentTemplate, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (!nodeSegment.empty())  {
        segmentInfo.reset(new DashSegmentTemplate(period, nodeSegment, parentSegmentInfo));
    } else {

        // Create a SegmentList object if we can find a SegmentList node
        nodeSegment = node.findChild(constants::nodeNameSegmentList, constants::xmlns, porting::XmlNsCaseInsensitive);
        if (!nodeSegment.empty())  {
            segmentInfo.reset(new DashSegmentList(period, nodeSegment, parentSegmentInfo));
        } else {

            // Log an error if we come across a SegmentBase node
            nodeSegment = node.findChild(constants::nodeNameSegmentBase, constants::xmlns, porting::XmlNsCaseInsensitive);
            if (!nodeSegment.empty())  {
                porting::XMLNode nodeBaseURL = node.findChild(constants::nodeNameBaseURL, constants::xmlns, porting::XmlNsCaseInsensitive);
                if(!nodeBaseURL.empty()) {
                    segmentInfo.reset(new DashSegmentBase(period, nodeSegment, parentSegmentInfo));
                } else {
                    // Error! BaseURL is mandatory if it's sub-segment
                }
            } else {
                // This function is called by DashPeriod which only expects SegmentTemplate.
                // As we cannot check if it is the case, do not leave error log
                // LOG_ERROR("DASH - Undefined Segment information");
                // There could be representations without segment information, like TTML. If any baseURL is available, then create DashSegmentDefault.
                // Now when we are here, check if the parent level has segment list/base/template. If yes, that means there are segment information
                // available for this level as well.
                if( hasSegmentInfo == false ) {
                    porting::XMLNode nodeBaseURL = node.findChild(constants::nodeNameBaseURL, constants::xmlns, porting::XmlNsCaseInsensitive);
                    if(!nodeBaseURL.empty()) {
                        segmentInfo.reset(new DashSegmentDefault(period, nodeSegment, parentSegmentInfo));
                    } else {
                        // Error! BaseURL is mandatory if it's sub-segment.
                    }
                } else {
                    //It is ok not to have segment list/template/base at this level as long as parent has it.
                }
            }
        }
    }

    return segmentInfo;
}

DashSegmentInfo::DashSegmentInfo(DashPeriod *const period,
                                 const porting::XMLNode &node,
                                 const porting::shared_ptr<DashSegmentInfo>& parentSegmentInfo)
    : m_parentSegmentInfo(parentSegmentInfo)
    , m_period(period) {

    // Retrieve the startNumber attribute
    porting::XMLAttribute attr = node.findAttribute(constants::attrNameStartNumber);
    if (!attr.empty()) {
        m_startNumber = attr.valueAsUint();
    }

    // Retrieve any specified SegmentBase@timescale attribute
    attr = node.findAttribute(constants::attrNameTimescale);
    if (!attr.empty()) {
        m_timescale = attr.valueAsUint();
    }
    // Retrieve any specified SegmentBase@presentationTimeOffset attribute
    attr = node.findAttribute(constants::attrNamePresentationTimeOffset);
    if (!attr.empty()) {
        m_presentationTimeOffset = static_cast<porting::uint64_t>(attr.valueAsDouble()); //In time scale units.
    }

    // Retrieve the segment duration attribute (in timescale units)
    attr = node.findAttribute(constants::attrNameDuration);
    if (!attr.empty()) {
        m_averageSegmentDuration = static_cast<porting::uint64_t>(attr.valueAsDouble());  // in m_timescale units
    }

    // Look for SegmentTimeline information
    porting::XMLNode nodeTimeline = node.findChild(constants::nodeNameSegmentTimeline, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (!nodeTimeline.empty())  {
        // Clear the timeline to start
        m_timeline.clear();

        // Initialise a calculated period duration
        porting::uint64_t periodDuration = 0;
        porting::uint64_t timeOffset = 0;
        porting::uint64_t numberOfTimeLines=0;
        porting::uint64_t totalTimeLineDuration=0;

        // Now setup all the S structures
        // Pre-set segmentCount to 0 because it's setup to -1 in initialization
        m_segmentCount = 0;

        // Iterating the XML nodes is costly (in CPU cycles) so (if we have a large timeline) we only want to do it once
        // so we can't get size of the timeline in advance in order to size our vector.
        for (porting::XMLNode nodeS = nodeTimeline.findChild(constants::nodeNameSegmentTimelineS, constants::xmlns, porting::XmlNsCaseInsensitive);
            !nodeS.empty(); nodeS = nodeS.nextSibling(constants::nodeNameSegmentTimelineS, constants::xmlns, porting::XmlNsCaseInsensitive)) {
            porting::uint64_t time = timeOffset;
            porting::uint64_t duration = m_averageSegmentDuration;
            int repeat = 0;

            numberOfTimeLines++;
            // Find or default the repeat attribute
            attr = nodeS.findAttribute(constants::attrNameTimelineRepeat);
            if (!attr.empty()) {
                repeat = attr.valueAsInt();
            }

            // Find the duration attribute
            attr = nodeS.findAttribute(constants::attrNameTimelineDuration);
            if (!attr.empty()) {
                duration = static_cast<porting::uint64_t>(attr.valueAsDouble());
                totalTimeLineDuration += duration;
            }

            // Find the time attribute
            attr = nodeS.findAttribute(constants::attrNameTimelineTime);
            if (!attr.empty()) {
                time = static_cast<porting::uint64_t>(attr.valueAsDouble());
            }

            //TimelineS timelineElement(time, duration, repeat);
            // push_back() is less efficient than operator[] access, but it's more efficient (for a large
            // timeline) than iterating more than once over the XML nodes.
            // c++11 and emplace_back would be better...
            m_timeline.push_back(TimelineS(time, duration, repeat));

            timeOffset = time + duration + ((repeat > 0) ? (duration * repeat) : 0);
        }

        if(numberOfTimeLines==1){
            m_averageSegmentDuration = totalTimeLineDuration;
        }

        for (porting::vector<TimelineS>::iterator sIter = m_timeline.begin(); sIter != m_timeline.end(); ++sIter) {
            if (sIter->repeat < 0) {
                const porting::vector<TimelineS>::iterator peekIter = sIter + 1;
                uint64_t repeatDuration = peekIter != m_timeline.end() ? peekIter->time - sIter->time : DashCommon::convertMsToTimescale(period->getDuration(), m_timescale) - periodDuration;
                int repeatCount = 0;
                while(repeatDuration >= sIter->duration){
                    ++m_segmentCount;
                    ++repeatCount;
                    periodDuration += sIter->duration;
                    repeatDuration -= sIter->duration;
                }
                if (repeatCount > 0) {
                    // covert negative repeat to positive repeat once we know how much to repeat by
                    sIter->repeat = repeatCount - 1;
                } else {
                    // bad case, can't repeat at all?
                    // 1. The meaning of repeat==-1 is not 'open ended' any more after this point it just means 0 segments.
                    // 2. ::align() uses the repeat as 'actual count - 1'.
                    // 3. Other functions getSegmentXXX etc are mostly limited by parameters (index, seek times) and
                    //    updated to ignore repeat < -1 so that it behaves like the <S> entry did not exist.
                    // Force to -1 if it was [-∞,-2] for some reason.
                    sIter->repeat = -1;
                }
            } else {
                m_segmentCount += static_cast<porting::uint64_t>(sIter->repeat + 1);
                periodDuration += static_cast<porting::uint64_t>(sIter->repeat + 1) * sIter->duration;
            }
        }

        // This used to be only for Live. Retaining the block level as is as to make it easier to
        // trace the history. The 'task' here currently involves:
        // 1. Ignoring segment references outside a clipping threshold (AST, or period end time).
        // 2. Adding 'phantom' (.valid = false) segments for gaps found.
        {
            porting::uint64_t timescale = getSegmentInfoItem(SEGMENT_INFO_TIMESCALE);

            m_timelineTimeBase = static_cast<porting::int64_t>(DashCommon::convertMsToTimescale(m_period->getPeriodStartTime(), timescale))
                + static_cast<porting::int64_t>(DashCommon::convertMsToTimescale(m_period->getAvailabilityStartTime()(), timescale));

            porting::int64_t prescribedDuration = static_cast<porting::int64_t>(DashCommon::convertMsToTimescale(m_period->getDuration(DashPeriod::PrescribedDuration), timescale));
            porting::int64_t periodEndTime = m_timelineTimeBase + prescribedDuration;
            porting::uint64_t l_availableSegmentCount = 0;

            m_availabilityCutOff = periodEndTime;

            if (m_period->getNow().isValid()) {
                porting::int64_t now = static_cast<porting::int64_t>(DashCommon::convertMsToTimescale(m_period->getNow()(), timescale));
                if (now < m_availabilityCutOff) {
                    m_availabilityCutOff = now;
                }
            }

            if (prescribedDuration > 0) {
                porting::int64_t pto = static_cast<porting::int64_t>(getPresentationTimeOffset());
                porting::int64_t timeCursor = 0, prevSegmentTime = 0;
                porting::uint64_t prevEnd_t = 0;
                int segmentIndex = 0;
                for (porting::vector<TimelineS>::iterator sIter = m_timeline.begin(); sIter != m_timeline.end(); ++sIter) {
                    timeCursor = m_timelineTimeBase + static_cast<porting::int64_t>(sIter->time) - pto;
                    int r=sIter->repeat;
                    for (; r >= 0; r--) {
                        // If only whole segments are to be counted,
                        // check if availability cut off is > (timeCursor + duration)
                        if (m_availabilityCutOff > timeCursor) {
                            l_availableSegmentCount++;
                        } else {
                            LOG_LOW("Excluding segment at timeCursor " + porting::lexical_cast<porting::string>(timeCursor)
                                    + " l_availableSegmentCount = " + );
                        }

                        // Carry the current instance duration alone or with additional filler duration.
                        TimelineS filler(static_cast<porting::uint64_t>(prevEnd_t), sIter->duration, 0);
                        if (prevSegmentTime > 0) {
                            porting::uint64_t discontinuityTs = static_cast<porting::uint64_t>(timeCursor - prevSegmentTime);
                            porting::uint64_t discontinuity = DashCommon::convertTimescaleToMs(discontinuityTs, getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));
                            if (discontinuity > 200) { // Dont do this with small gaps.
                                filler.duration = discontinuityTs;
                                filler.valid = false;
                                porting::vector<TimelineS>::iterator fillerIter = m_timeline.insert(sIter, filler);

                                filler.duration += sIter->duration;
                                sIter = fillerIter + 1; // Carry on to the next.
                                segmentIndex ++;

                                // Inform about the filled added.
                                l_availableSegmentCount++;
                                m_segmentCount ++;
                                LOG_LOW("Adding filler segment of " + porting::lexical_cast<porting::string>(discontinuity) + "ms @ "
                                        + porting::lexical_cast<porting::string>(filler.time) + "ts"); // ts means timescale units.
                            }
                        }
                        if (prevEnd_t <= 0) {
                            prevEnd_t = sIter->time;
                        }
                        prevEnd_t += filler.duration; // After filler is added
                        timeCursor += static_cast<porting::int64_t>(sIter->duration); // The base timeline.
                        prevSegmentTime = timeCursor;
                        segmentIndex ++;
                    }
                }
            }
            // Not derivable from Period and outer elements.
            else if (m_period->getAssetType() != ABR_ASSET_TYPE_LIVE) {
                l_availableSegmentCount = m_segmentCount;
            }

            LOG_LOW("Timeline segment count "
                    + porting::lexical_cast<porting::string>(m_segmentCount) + " -> " + porting::lexical_cast<porting::string>(l_availableSegmentCount)
                    + ", times = [cutoff(ts)=" + porting::lexical_cast<porting::string>(m_availabilityCutOff)
                    + ", now(ms)=" + (m_period->getNow().isValid() ? porting::lexical_cast<porting::string>(m_period->getNow()()) :"unavailable")
                    + ", p_end(ts)=" + porting::lexical_cast<porting::string>(periodEndTime)
                    + ", p_dur_presc(ts)=" + porting::lexical_cast<porting::string>(prescribedDuration)+"]");

            if (m_segmentCount > l_availableSegmentCount) {
                m_segmentCount = l_availableSegmentCount;
            }
        }

        m_segmentCountUnaligned = m_segmentCount;

        /* Internally we keep the raw numbers around, but anything that's
         * exported outside of segmentInfo is converted to mSec. For this reason
         * we'll convert the calculated period into mSec before we push it to
         * m_period.
         */
        m_calculatedPeriodDurationMs =
            DashCommon::convertTimescaleToMs(periodDuration,
                                             getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));

        // Set the calculated duration of the period (in units of milliSeconds)
        m_period->setCalculatedDuration(m_calculatedPeriodDurationMs);
    }
}

// This could be made redundant and removed if and when changes for
// delivery of partial segments to the host are done so the upper layer
// of MPD processing does not have to concern itself with whats likely
// to be 'mostly' matching segments across adaptation sets.
void DashSegmentInfo::overrideSegmentCount(porting::uint64_t overrideCount) {
    m_segmentCountUnaligned = m_segmentCount = overrideCount;
}

void DashSegmentInfo::align(porting::shared_ptr<DashSegmentInfo> tbdSegInfo) {
    // compare m_timeline's entries to see if the new timeline's first entry appears in the old one
    if (tbdSegInfo.get()) {
        porting::vector<TimelineS> tempTimeline;
        uint64_t newStart = m_timeline.empty() ? 0ull : uint64_t(m_timeline.begin()->time);
        bool complete = false;
        for (porting::vector<TimelineS>::const_iterator iter = tbdSegInfo->m_timeline.begin(); iter != tbdSegInfo->m_timeline.end() && !complete; ++iter) {
            uint64_t repeatCount = 0;
            if (iter->repeat >= -1) {
                // -1 is not 'open ended' its just repeat+1 (0 segments).
                repeatCount = static_cast<uint64_t>(iter->repeat + 1);
            } else {
                // No point dealing with <= -2, Should not have come here. Now that it has, consider it empty.
                LOG_WARNING("Uncooked negative repeat. S@r=" + porting::lexical_cast<porting::string>(iter->repeat) +
                            "S@t=" + porting::lexical_cast<porting::string>(iter->time) +
                            "S@d=" + porting::lexical_cast<porting::string>(iter->duration));
            }
            for (uint64_t i = 0; i < repeatCount; ++i) {
                uint64_t oldTime = iter->time + (iter->duration * i);
                if (newStart == oldTime) {
                    // we've added everything we would want to add
                    complete = true;
                    break;
                } else if ((newStart > 0) && (newStart < oldTime)) {
                    // @TODO: Use PTO to create a timeline with common base. Currently the addition of
                    // (newStart > 0) just prevents 'ignoring' of some (AD) periods where the S@t is not
                    // 'pre' aligned to the stream time (we've to use PTO and period start to properly do it.
                    LOG_ERROR("This playlist appears to be older ("+ porting::lexical_cast<porting::string>(newStart)
                              +") than the last one ("+porting::lexical_cast<porting::string>(oldTime)
                              +"), have you time travelled?");
                } else {
                    // if the old time is smaller, add it to a timeline that will become the new timeline.
                    TimelineS s;
                    s.time = oldTime;
                    s.duration = iter->duration;
                    s.repeat = 0;
                    s.valid = iter->valid;
                    tempTimeline.push_back(s);
                }
            }
        }

        if (!tempTimeline.empty()) {
            // Now we need to add the temp timeline to the start of the new timeline... If only we used c++ 11...
            tempTimeline.swap(m_timeline);
            m_segmentCount += m_timeline.size();
            for (porting::vector<TimelineS>::const_iterator iter = tempTimeline.begin(); iter != tempTimeline.end(); ++iter) {
                m_timeline.push_back(*iter);
            }
        }
    }

}

DashSegmentInfo::SegmentInfoType DashSegmentInfo::getType() const {
    return SEGMENT_INFO_NONE;
}

const porting::shared_ptr<DashSegmentInfo> DashSegmentInfo::getParentSegmentInfo() const {
    return m_parentSegmentInfo;
}

porting::uint64_t DashSegmentInfo::getSegmentInfoItem(const SegmentInfoItem itemType) const {

    // Setup the required item
    porting::uint64_t value = 0;
    bool hasDefaultValue = false;
    switch (itemType) {
    case SEGMENT_INFO_AVERAGE_DURATION:
        value = m_averageSegmentDuration;
        hasDefaultValue = m_averageSegmentDuration.isDefault();
        break;
    case SEGMENT_INFO_START_NUMBER:
        value = m_startNumber;
        hasDefaultValue = m_startNumber.isDefault();
        break;
    case SEGMENT_INFO_SEGMENT_COUNT:
        value = m_segmentCount;
        hasDefaultValue = m_segmentCount.isDefault();
        break;
    case SEGMENT_INFO_TIMESCALE:
        value = m_timescale;
        hasDefaultValue = m_timescale.isDefault();
        break;
    case SEGMENT_INFO_PRESENTATION_TIME_OFFSET:
        value = m_presentationTimeOffset;
        hasDefaultValue = m_presentationTimeOffset.isDefault();
        break;
    case SEGMENT_INFO_SEGMENT_COUNT_UNALIGNED:
        value = m_segmentCountUnaligned;
        hasDefaultValue = m_segmentCountUnaligned.isDefault();
        break;
    default:
        // default case required for MISRA compliance - if this is an error it needs to be handled as such
        break;
    }

    // If the item is unspecified...
    if (hasDefaultValue) {
        if (m_parentSegmentInfo.get() != 0) {
            // I have a parent SegmentInfo so redirect the request
            value = m_parentSegmentInfo->getSegmentInfoItem(itemType);
        } else {
            // No parent SegmentInfo so just take the default value
            value = m_defaultValues[itemType];
        }
    }

    return value;
}

const porting::vector<DashSegmentInfo::TimelineS> &DashSegmentInfo::getTimeline() const {

    // Return my timeline if there is any data in it, or if I don't have a parent SegmentInfo object
    return (!m_timeline.empty() || (m_parentSegmentInfo.get() == 0)) ? m_timeline

        // Otherwise query my parent for SegmentInfo
        : m_parentSegmentInfo->getTimeline();
}

uint64_t DashSegmentInfo::getTimescale() const {
    return m_timescale.value();
}

uint64_t DashSegmentInfo::getPresentationTimeOffset() const {
    return m_presentationTimeOffset.value();
}

uint64_t DashSegmentInfo::getSegmentCount() const {
    return m_segmentCount.value();
}

void DashSegmentInfo::swapTimeLine(porting::vector<TimelineS>& timeLineSList) {
    m_timeline.swap(timeLineSList);
}

void DashSegmentInfo::setTimescale(const unsigned int timescale) {
    m_timescale = timescale;
}

void DashSegmentInfo::setSegmentCount(const unsigned int segmentCount) {
    m_segmentCount = segmentCount;
    m_segmentCountUnaligned = segmentCount;
}

unsigned long DashSegmentInfo::getSegmentIndexForSeekPosition(const porting::uint64_t &seekPosMs) const {

    // Initialise the return value
    unsigned long segmentIndex = 0;

    porting::uint64_t seekPosTimescale =
        DashCommon::convertMsToTimescale(seekPosMs, getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));

    // If we have a timeline we can work it out directly
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {

        // Walk through the timeline
        bool found = false;
        porting::uint64_t duration = 0;
        for (size_t i = 0; i < timeline.size() && !found; i++) {
            for (int i2 = 0; i2 <= timeline[i].repeat && !found; i2++) {
                duration += timeline[i].duration;
                if (duration > seekPosTimescale) {
                    found = true;
                } else {
                    ++segmentIndex;
                }
            }
        }
    } else {
        // Otherwise we have to calculate it using the average duration of a segment
        porting::uint64_t averageDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        if (averageDuration) {
            segmentIndex = static_cast<unsigned long>(seekPosTimescale / averageDuration);
        }
    }

    return segmentIndex;
}

porting::uint64_t DashSegmentInfo::getDurationUntilSegmentIndex(const unsigned int segmentIndex) const {

    // Initialise the return value
    porting::uint64_t duration = 0;

    // If we have a timeline we can work it out directly
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {

        // Walk through the timeline S elements
        bool found = false;
        unsigned int index = 0;
        for (unsigned int i = 0; i < timeline.size() && !found; i++) {
            // Walk through the occurences of this S element
            for (int i2 = 0; i2 <= timeline[i].repeat && !found; i2++) {
                ++index;
                if (index > segmentIndex) {
                    found = true;
                } else {
                    duration += timeline[i].duration;
                }
            }
        }
    } else {
        // Otherwise we have to calculate it using the average duration of a segment
        const porting::uint64_t aveSegmentDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        if (!aveSegmentDuration) {
            LOG_ERROR("No timeline or average segment duration specified in this Period.");
        } else {
            duration = segmentIndex * aveSegmentDuration;
        }
    }

    // This value is currently in timescale units, convert to mSec before publishing it
    return DashCommon::convertTimescaleToMs(duration, getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));
}

porting::pair<DashSegmentInfo::TimeAndDuration, porting::uint64_t> DashSegmentInfo::getTimeAndDurationOfSegmentIndex(const unsigned int segmentIndex) const {

    TimeAndDuration timeAndDuration;
    porting::uint64_t durationMs = 0; // Duration in MS with error diffusion.
    porting::uint64_t timescale = getSegmentInfoItem(SEGMENT_INFO_TIMESCALE);

    // See if I contain any timeline information
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {

        // Walk through each timeline item
        unsigned int index = 0;
        double diffuseError = 0;

        porting::vector<TimelineS>::const_iterator iter;
        for (iter = timeline.begin(); iter != timeline.end(); ++iter) {
            // Note: Only '-1' as negative repeat is expected here.

            if (iter->repeat >= -1) {
                index += static_cast<unsigned int>(iter->repeat + 1);

                if (iter->repeat > -1) {
                    durationMs = DashCommon::convertTimescaleToMsWithErrorDiffusion(iter->duration, timescale, diffuseError);
                }

                if (index > segmentIndex) {

                    timeAndDuration.time = iter->time;

                    // Constant across single <S>.
                    timeAndDuration.duration = iter->duration;
                    timeAndDuration.valid = iter->valid;

                    if (iter->repeat > 0) {
                        for (index -= static_cast<unsigned int>(iter->repeat); index <= segmentIndex; ++index) {
                            timeAndDuration.time += iter->duration;
                            durationMs = DashCommon::convertTimescaleToMsWithErrorDiffusion(iter->duration, timescale, diffuseError);
                        }
                    }
                    break;
                } else {
                    for (int repeat = 1; (repeat <= iter->repeat); repeat++) {
                        durationMs = DashCommon::convertTimescaleToMsWithErrorDiffusion(iter->duration, timescale, diffuseError);
                    }
                }
            } else {
                LOG_WARNING("Uncooked negative repeat. S@r=" + porting::lexical_cast<porting::string>(iter->repeat) +
                            "S@t=" + porting::lexical_cast<porting::string>(iter->time) +
                            "S@d=" + porting::lexical_cast<porting::string>(iter->duration));
            }
        }

        if ((!durationMs)
            || (!timeAndDuration.duration)
            || (iter == timeline.end()))
        {
            /* We shouldn't ever get here, but if we do then log an error and
             * just return a guestimate for the display time based on the
             * average segment duration
             */
            LOG_ERROR("Unable to find a segmentInfo->time for segment index " +
                      porting::lexical_cast<porting::string>(segmentIndex) +
                      " in the segment timeline." +);
            porting::uint64_t avgDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
            timeAndDuration.duration = avgDuration;
            durationMs = DashCommon::convertTimescaleToMs(avgDuration, timescale);
            if (iter == timeline.end()) {
                timeAndDuration.time = avgDuration * segmentIndex;
            }
        }
    } else {
        porting::uint64_t avgDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        timeAndDuration.duration = avgDuration;
        timeAndDuration.time = avgDuration * segmentIndex;
        durationMs = DashCommon::convertTimescaleToMs(avgDuration, timescale);
    }

    return porting::make_pair(timeAndDuration, durationMs);
}

// Meant for use by getSegmentInfoForSegmentIndexRange to another additional O(n) for getting multiple duration values.
size_t DashSegmentInfo::getDurationOfSegmentRange(const unsigned long start, const unsigned long end, porting::vector<DurationMs> &durations) const {
    if (start > end) {
        return 0; // Could invert but that would make it confusing.
    }

    size_t count = 0;
    DurationMs duration = 0;
    porting::uint64_t timescale = getSegmentInfoItem(SEGMENT_INFO_TIMESCALE);

    // See if I contain any timeline information
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {
        // Walk through each timeline item
        unsigned int index = 0;
        double diffuseError = 0;
        for (porting::vector<TimelineS>::const_iterator iter = timeline.begin(); iter != timeline.end(); ++iter) {
            for (int repeat = 0; (repeat <= iter->repeat); repeat++) {
                duration = static_cast<DurationMs>(DashCommon::convertTimescaleToMsWithErrorDiffusion(iter->duration, timescale, diffuseError));
                if ((index >= start) && (index <= end)) {
                    durations.push_back(duration);
                    count ++;
                }
                index++;
            }
            if (index > end) {
                break;
            }
        }
    } else {
        duration = static_cast<DurationMs>(DashCommon::convertTimescaleToMs(getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION), timescale));
        for (size_t i=start; i<=end; i++) {
            durations.push_back(duration);
            count ++;
        }
    }

    return count;
}

porting::uint64_t DashSegmentInfo::getTimeOfSegmentIndex(const unsigned int segmentIndex) const {
    porting::pair<DashSegmentInfo::TimeAndDuration, porting::uint64_t> timeAndDuration =
        getTimeAndDurationOfSegmentIndex(segmentIndex);
    return timeAndDuration.first.time;
}
porting::uint64_t DashSegmentInfo::getDurationOfSegmentIndex(const unsigned int segmentIndex) const {
    porting::pair<DashSegmentInfo::TimeAndDuration, porting::uint64_t> timeAndDuration =
        getTimeAndDurationOfSegmentIndex(segmentIndex);
    return timeAndDuration.second;
}

porting::uint64_t DashSegmentInfo::getPresentationTimeOfSegmentIndex(const unsigned int segmentIndex,
                                                                     const porting::int64_t offsetTimescale,
                                                                     const bool offsetByStartNumber) const
{
    // If the segment is part of timeline, the value of attribute S@t will
    // be considered 'sampleTime'.
    // as per Dash spec ISO_IEC_23009(5.3.9.5.3)If there is no SegmentTimeline, the sampleTime will be set like below:
    // if the @duration attribute is present, then the time address is determined by replacing the $Time$ identifier with
    // ((k-1) + (kStart-1))* @duration with kStart the value of the @startNumber attribute, if present, or 1 otherwise. Further,
    // the media time of the Segment shall be accurately expressed by the MPD information in the following sense:
    // the value ((k-1) + (kStart-1))* @duration is identical to the earliest presentation time in the segment.
    porting::uint64_t sampleTime = getTimeOfSegmentIndex(segmentIndex);

    // See if I contain any timeline information
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (timeline.empty() && offsetByStartNumber) {
        porting::uint64_t startNumber = getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_START_NUMBER);
        if (startNumber < 1) {
            startNumber = 1;
        }
        sampleTime += ((startNumber-1) * m_averageSegmentDuration);
    }
    porting::uint64_t pto = getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_PRESENTATION_TIME_OFFSET);
    sampleTime = static_cast<porting::uint64_t>(offsetTimescale + ((sampleTime > pto) ? (sampleTime - pto) : 0));
    return sampleTime;
}

bool DashSegmentInfo::isTimelineAvailable() const {
    return !getTimeline().empty();
}


} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
