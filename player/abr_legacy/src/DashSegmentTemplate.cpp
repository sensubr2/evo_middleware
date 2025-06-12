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

#include "DashSegmentTemplate.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "PortableObjectsXML.h"
#include "Uri.h"

namespace legacy_abr {

namespace dash {

// String replacements
const porting::string DashSegmentTemplate::m_replaceDollars = "$$";
const porting::string DashSegmentTemplate::m_replaceValueDollars = "$";
const porting::string DashSegmentTemplate::m_replaceRepresentationID = "$RepresentationID$";

// Numeric replacements
const porting::string DashSegmentTemplate::m_replaceNumber = "$Number";
const porting::string DashSegmentTemplate::m_replaceBandwidth = "$Bandwidth";
const porting::string DashSegmentTemplate::m_replaceTime = "$Time";

// This function is bad, it would be easy to crash the client with an evil dash template specifier - eg $Number%llu%n$ would write an attacker controlled value into memory somewhere, no check for overflowing buf, ... 
// CQ1836105
porting::string DashSegmentTemplate::replace(const porting::string &input, const porting::string &search, const porting::uint64_t replace) {

    // Initialise the result string
    porting::string result;

    // Setup some stuff for the replace loop
    size_t searchLen = search.length();
    size_t start = 0;
    size_t end = 0;
    while (end != porting::string::npos) {

        // Find the next substring
        end = input.find(search.c_str(), start);
        if (end != porting::string::npos) {
            
            // Copy the string up to this point
            result += input.substr(start, end - start);
            
            // Initialise a format specifier string
            porting::string format("%");

            // Find any format specifier
            end += searchLen;
            if (input.at(end) == '%') {
                size_t endFormat = input.find("$", ++end);
                if (endFormat != porting::string::npos) {
                    format += input.substr(end, endFormat - end);
                    end = endFormat + 1;
                }
            } else {
                // Otherwise just update the end pointer
                end = input.find("$", end);
                if (end != porting::string::npos) {
                    end++;
                }
            }

            // Finish the format specifier
            format += "llu";
            
            // Format the number and incorporate it into the result
            char buf[256];
            porting::abr_sprintf(buf, format.c_str(), replace);
            result += buf;
                        
            // Update the start pointer
            if (end) {
                start = end;
            }
        }
    }
    
    // Copy the last but of the source string
    result += input.substr(start);
    return result;
}

DashSegmentTemplate::DashSegmentTemplate(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo)
    : DashSegmentInfo(period, node, parentSegmentInfo) {

    // Retrieve the SegmentTemplate@media value
    porting::XMLAttribute attr = node.findAttribute(constants::m_attrNameMedia);
    if (!attr.empty()) {
        m_media = attr.valueAsString();
    }
    
    // Retrieve the SegmentTemplate@initialization value
    attr  = node.findAttribute(constants::m_attrNameInitialization) ;
    if (!attr.empty()) {
        m_initialization = attr.valueAsString();
        LOG_MESSAGE("[Init Segment] template initURL (SegmentTemplate@initialization): " + m_initialization.c_str());
    } else {
        // Retrieve the SegmentTemplate.Initialization value
        porting::XMLNode nodeInit = node.findChild(constants::m_nodeNameInitialization);
        if (!nodeInit.empty()) {
            // Find the Initialization@sourceURL attribute
            porting::XMLAttribute attrSourceURL = nodeInit.findAttribute(constants::m_attrNameSourceURL);
            if (!attrSourceURL.empty()) {
                m_initialization = attrSourceURL.valueAsString();
                LOG_MESSAGE("[Init Segment] template initURL (SegmentTemplate.Initialization): " + m_initialization.c_str());
            }
        }
    }

    // At this point the DashSegmentInfo constructor may already have setup m_segmentCount through a segmentTimeline construct
    // but if it hasn't we now have an opportunity to work out the segment count
    if (getTimeline().empty()) {
        
        // To work out segment count we need period duration and average duration of each segment
        porting::uint64_t periodDuration = period->getDuration();
        porting::uint64_t averageSegmentDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
        if (periodDuration && averageSegmentDuration) {
            const unsigned int segmentCount = static_cast<unsigned int>(periodDuration / averageSegmentDuration);
            setSegmentCount(segmentCount);
        }
    }
}

DashSegmentTemplate::SegmentInfoType DashSegmentTemplate::getType() const {
    return SEGMENT_INFO_TEMPLATE;
}
    
porting::string DashSegmentTemplate::getMedia() const {
    
    porting::string media; 
    
    // Return my media attribute if it is known, or if I don't have a parent SegmentInfo object
    if ( (!m_media.empty()) || 
         (getParentSegmentInfo().get() == 0) ||
         (getParentSegmentInfo()->getType() != SEGMENT_INFO_TEMPLATE) ) {
        media = m_media;
    } else {
        // Otherwise return query my parent SegmentInfo
        media = static_cast<const DashSegmentTemplate*>(getParentSegmentInfo().get())->getMedia();
    }

    return media;
}

porting::string DashSegmentTemplate::generateURI(const SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string
    porting::string uri = getMedia();

    // Replace any $RepresentationID$ occurances in the media string
    uri = porting::replace_all_copy(uri, m_replaceRepresentationID, segmentRequestInfo.representationID); 

    // Replace any $Number$ occurances in the media string
    const porting::uint64_t number = getSegmentInfoItem(SEGMENT_INFO_START_NUMBER) + static_cast<porting::uint64_t>(segmentRequestInfo.segmentIndex);
    uri = replace(uri, m_replaceNumber, number); 

    // Replace any $Bandwidth$ occurances in the media string
    const porting::uint64_t bandwidth = segmentRequestInfo.bandwidth;
    uri = replace(uri, m_replaceBandwidth, bandwidth); 
    
    // Get the timeline (if there is one) and check it contains enough segments to perform a replace
    const porting::vector<DashSegmentInfo::TimelineS> &timeline = getTimeline();
    if (timeline.size() > segmentRequestInfo.segmentIndex) {
        // Replace any $Time$ occurances in the media string - we do not have to worry about repeated timeline elements. If there
        // were any then the $Time$ would produce the same result for two different segments and the MPD would be invalid
        uri = replace(uri, m_replaceTime, timeline[segmentRequestInfo.segmentIndex].time); 
    } 

    // Replace any $$ occurances in the media string
    uri = porting::replace_all_copy(uri, m_replaceDollars, m_replaceValueDollars); 

    // If the URI is not absolute then we need to add on the baseURL
    uri = Uri::concatenateURIs(segmentRequestInfo.baseUrl, uri);
    
    return uri;
}

porting::string DashSegmentTemplate::generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const {
    porting::string uri;

    if (!m_initialization.empty()) {
        uri = m_initialization;
        // Replace any $RepresentationID$ occurances in the init string
        uri = porting::replace_all_copy(uri, m_replaceRepresentationID, segmentRequestInfo.representationID);
        // Replace any $Bandwidth$ occurances in the media string
        const porting::uint64_t bandwidth = segmentRequestInfo.bandwidth;
        uri = replace(uri, m_replaceBandwidth, bandwidth);

        // If the URI is not absolute then we need to add on the baseURL
        uri = Uri::concatenateURIs(segmentRequestInfo.baseUrl, uri);
    }

    return uri;
}

} // namespace dash

} // namespace legacy_abr

#endif
