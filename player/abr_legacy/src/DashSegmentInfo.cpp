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

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include <stdlib.h>

#include "DashSegmentInfo.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "DashSegmentList.h"
#include "DashSegmentTemplate.h"
#include "PortableObjectsXML.h"

namespace legacy_abr {

namespace dash {

/// Setup the map of default values for various SegmentInfo attributes
porting::map<DashSegmentInfo::SegmentInfoItem, porting::uint64_t> DashSegmentInfo::m_defaultValues =
    porting::map_list_of<DashSegmentInfo::SegmentInfoItem, porting::uint64_t>
        (DashSegmentInfo::SEGMENT_INFO_AVERAGE_DURATION, 0)
        (DashSegmentInfo::SEGMENT_INFO_START_NUMBER, 1)
        (DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT, 0)
        (DashSegmentInfo::SEGMENT_INFO_TIMESCALE, 1);


porting::shared_ptr<DashSegmentInfo> DashSegmentInfo::factory(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo) {

    // Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;

    // Create a SegmentTemplate object if we can find a SegmentTemplate node
    porting::XMLNode nodeSegment = node.findChild(constants::m_nodeNameSegmentTemplate);
    if (!nodeSegment.empty())  {
        segmentInfo.reset(new DashSegmentTemplate(period, nodeSegment, parentSegmentInfo));
    } else {

        // Create a SegmentList object if we can find a SegmentList node
        nodeSegment = node.findChild(constants::m_nodeNameSegmentList);
        if (!nodeSegment.empty())  {
            segmentInfo.reset(new DashSegmentList(period, nodeSegment, parentSegmentInfo));
        } else {

            // Log an error if we come across a SegmentBase node
            nodeSegment = node.findChild(constants::m_nodeNameSegmentBase);
            if (!nodeSegment.empty())  {
                LOG_ERROR("DASH - SegmentBase is not supported.");
            }
        }
    }

    return segmentInfo;
}

DashSegmentInfo::DashSegmentInfo(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo) :
    m_parentSegmentInfo(parentSegmentInfo),
    m_period(period) {

    // Retrieve the startNumber attribute
    porting::XMLAttribute attr = node.findAttribute(constants::m_attrNameStartNumber);
    if (!attr.empty()) {
        m_startNumber = attr.valueAsUint();
    }

    // Retrieve any specified SegmentBase@timescale attribute
    attr = node.findAttribute(constants::m_attrNameTimescale);
    if (!attr.empty()) {
        m_timescale = attr.valueAsUint();
    }

    // Retrieve the segment duration attribute (in timescale units)
    attr = node.findAttribute(constants::m_attrNameDuration);
    if (!attr.empty()) {

        // Store it in constants::m_durationTimescale units
        m_averageSegmentDuration = DashCommon::convertToInternalTimeUnits<porting::uint64_t>(attr.valueAsDouble(), getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));
    }

    // Look for SegmentTimeline information
    porting::XMLNode nodeTimeline = node.findChild(constants::m_nodeNameSegmentTimeline);
    if (!nodeTimeline.empty())  {

        // Count how many S elements in the timeline
        unsigned int sIndex = 0;
        for (porting::XMLNode nodeS = nodeTimeline.findChild(constants::m_nodeNameSegmentTimelineS);
            !nodeS.empty();
            nodeS = nodeS.nextSibling(constants::m_nodeNameSegmentTimelineS)) {
            sIndex++;
        }

        // Resize my timeline vector accordingly
        m_timeline.resize(sIndex);

        // Initialise a calculated period duration
        porting::uint64_t periodDuration = 0;

        // Now setup all the S structures
        sIndex = 0;
        m_segmentCount = 0;
        for (porting::XMLNode nodeS = nodeTimeline.findChild(constants::m_nodeNameSegmentTimelineS);
            !nodeS.empty();
            nodeS = nodeS.nextSibling(constants::m_nodeNameSegmentTimelineS)) {

            // Find or default the repeat attribute
            attr = nodeS.findAttribute(constants::m_attrNameTimelineRepeat);
            if (!attr.empty()) {
                m_timeline[sIndex].repeat = attr.valueAsInt();
            } else {
                m_timeline[sIndex].repeat = 0;
            }

            // Find the duration attribute
            attr = nodeS.findAttribute(constants::m_attrNameTimelineDuration);
            if (!attr.empty()) {

                // store in constants::m_durationTimescale units 
                m_timeline[sIndex].duration = DashCommon::convertToInternalTimeUnits<porting::uint64_t>(attr.valueAsDouble(), getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));
            } else {
                m_timeline[sIndex].duration = 0;
            }

            // Find the time attribute
            attr = nodeS.findAttribute(constants::m_attrNameTimelineTime);
            if (!attr.empty()) {

                // store in constants::m_durationTimescale units
                m_timeline[sIndex].time = DashCommon::convertToInternalTimeUnits<porting::uint64_t>(attr.valueAsDouble(), getSegmentInfoItem(SEGMENT_INFO_TIMESCALE));
            } else {
                m_timeline[sIndex].time = 0;
            }

            // Increase the segment count
            m_segmentCount += (m_timeline[sIndex].repeat + 1);

            // Increase the calculated duration
            periodDuration += ((m_timeline[sIndex].repeat + 1) * m_timeline[sIndex].duration);
            
            sIndex++;
        }

        // Set the calculated duration of the period (in constants::m_durationTimescale units)
        m_period->setCalculatedDuration(periodDuration);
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
    switch(itemType) {
        case SEGMENT_INFO_AVERAGE_DURATION :
            value = m_averageSegmentDuration;
            break;
        case SEGMENT_INFO_START_NUMBER :
            value = m_startNumber;
            break;
        case SEGMENT_INFO_SEGMENT_COUNT :
            value = m_segmentCount;
            break;
        case SEGMENT_INFO_TIMESCALE :
            value = m_timescale;
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    // If the item is unspecified...
    if (value == m_unspecifiedItem) {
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

void DashSegmentInfo::setSegmentCount(const unsigned int segmentCount) {
    m_segmentCount = segmentCount;
}

unsigned long DashSegmentInfo::getSegmentIndexForSeekPosition(const porting::uint64_t &seekPos) const {

    // Initialise the return value
    unsigned long segmentIndex = 0;

    // If we have a timeline we can work it out directly
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {

        // Walk through the timeline
        bool found = false;
        porting::uint64_t duration = 0;
        for (size_t i = 0; i < timeline.size() && !found; i++) {

            // Walk through the occurences of this S element
            for (unsigned int i2 = 0; i2 <= timeline[i].repeat && !found; i2++) {
                duration += timeline[i].duration;
                if (duration > seekPos) {
                    found = true;
                } else {
                    segmentIndex++;
                }
            }
        }
    } else {
        // Otherwise we have to calculate it using the average duration of a segment
        porting::uint64_t averageDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        if (averageDuration) {
            segmentIndex = static_cast<unsigned long>(seekPos / averageDuration);
        }
    }

    return segmentIndex;
}

porting::uint64_t DashSegmentInfo::getDurationToSegmentIndex(const unsigned int segmentIndex) const {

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
            for (unsigned int i2 = 0; i2 <= timeline[i].repeat && !found; i2++) {
                index++;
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

    return duration;
}


void DashSegmentInfo::populateDashDocWithSegmentTimeline(porting::XMLNode &segmentList) const {

    // Add the timescale attribute
    segmentList.appendAttribute(constants::m_attrNameTimescale).setValue(constants::m_durationTimescale);

    // If we have any actual timeline information then we can add it directly
    const porting::vector<TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {
        addTimelineToDoc(segmentList, timeline);
        
        // We also should set the attribute indicating that the timeline is accurate
        porting::XMLNode mpdNode = segmentList.getParent().getParent().getParent();
        if (!mpdNode.empty()) {
            mpdNode.appendAttribute(dash::constants::m_attrNameAccurateTimeline).setValue(porting::string(dash::constants::m_attrValueAccurateTimeline));
        }
    } else {

        // Otherwise we need to generate one
        unsigned int segmentCount = static_cast<unsigned int>(getSegmentInfoItem(SEGMENT_INFO_SEGMENT_COUNT));
        porting::vector<TimelineS> newTimeline;
        newTimeline.resize(segmentCount);

        // Create an individual entry for each segment
        TimelineS timelineS;
        timelineS.duration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        for (unsigned int i = 0; i < segmentCount; i++) {
            newTimeline[i] = timelineS;
        }

        // And add that
        addTimelineToDoc(segmentList, newTimeline);
    }
}

void DashSegmentInfo::addTimelineToDoc(porting::XMLNode &segmentList, const porting::vector<TimelineS> &timeline) const {

    // Add the timeline node
    porting::XMLNode segmentTimeline = segmentList.appendChild(constants::m_nodeNameSegmentTimeline);

    // Create the timeline info
    porting::uint64_t time = 0;
    for (porting::vector<TimelineS>::const_iterator iter = timeline.begin(); iter != timeline.end(); ++iter) {
        for (unsigned int i = 0; i <= iter->repeat; i++) {
            porting::XMLNode segmentTimelineS = segmentTimeline.appendChild(constants::m_nodeNameSegmentTimelineS);
            segmentTimelineS.appendAttribute(constants::m_attrNameTimelineDuration).setValue(iter->duration);
            segmentTimelineS.appendAttribute(constants::m_attrNameTimelineTime).setValue(time);
            time += iter->duration;
        }
    }
}

void DashSegmentInfo::populateDashDocWithSegmentList(porting::XMLNode &segmentList, SegmentRequestInfo &sri) const {

    const unsigned int segmentCount = static_cast<unsigned int>(getSegmentInfoItem(SEGMENT_INFO_SEGMENT_COUNT));
    for (unsigned int i = 0; i < segmentCount; i++) {
        sri.segmentIndex = i;
        porting::string url = generateURI(sri);
        porting::XMLNode segmentURL = segmentList.appendChild(constants::m_nodeNameSegmentURL);
        segmentURL.appendAttribute(constants::m_attrNameMedia).setValue(url);
    }
}

porting::uint64_t DashSegmentInfo::getDurationOfSegmentIndex(const unsigned int segmentIndex) const {
    
    //Initialise the return value
    porting::uint64_t duration = 0;
    
    // See if I contain any timeline information
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (!timeline.empty()) {
        
        // Walk through each timeline item
        unsigned int index = 0;
        for (porting::vector<TimelineS>::const_iterator iter = timeline.begin(); iter != timeline.end(); ++iter) {
            index += iter->repeat + 1;
            if (index > segmentIndex) {
                duration = iter->duration;
                if (duration != 0) {
                    break;
                }
            }
        }
        if (!duration) {
            
            // We shouldn't ever get here, but if we do then log an error and just return the average duration
            LOG_ERROR("Unable to find a duration for segment index " + 
                      porting::lexical_cast<porting::string>(segmentIndex) +
                      " in the segment timeline." +);
            duration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        }
    } else {
        
        // No timeline information so just return the average segment duration
        duration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
    }
    
    return duration;
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
