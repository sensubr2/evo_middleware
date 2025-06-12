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

#include "DashSegmentList.h"
#include "DashCommon.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashPeriod.h"
#include "PortableObjectsXML.h"
#include "Uri.h"

namespace legacy_abr {

namespace dash {

DashSegmentList::DashSegmentList(DashPeriod *const period, const porting::XMLNode &node, const porting::shared_ptr<DashSegmentInfo> parentSegmentInfo)
        : DashSegmentInfo(period, node, parentSegmentInfo) {

    // The SegmentList element may or may not contain a list of SegmentURLs. This is because it can appear at a several levels
    // in the DASH doc. At a higher level it might be present simply to setup other SegmentBase information that is then inherited
    // by other SegmentList elements at lower levels. eg. the SegmentTimeline 
    
    // Therefore we need to test that there is a SegmentList before doing anything
    porting::XMLNode nodeSegmentURL = node.findChild(constants::m_nodeNameSegmentURL);
    if (!nodeSegmentURL.empty()) {
    
        // At this point the DashSegmentInfo constructor may already have setup m_segmentCount through a segmentTimeline construct
        // but if it hasn't we now have an opportunity to count the segments up
        if (getTimeline().empty()) {
            
            // Blank loop to evaluate the segment count
            unsigned int segmentCount = 0;
            for (; !nodeSegmentURL.empty(); nodeSegmentURL = nodeSegmentURL.nextSibling(constants::m_nodeNameSegmentURL)) {
                segmentCount++;
            }
            setSegmentCount(segmentCount);

            // This is also an opportunity to calculate the period duration from segment count and average duration.
            // DASH spec (5.3.9.6.1) says there will either be MultipleSegmentBase@duration or SegmentTimeline but
            // not both.
            porting::uint64_t averageSegmentDuration = getSegmentInfoItem(SEGMENT_INFO_AVERAGE_DURATION);
            if (averageSegmentDuration) {
                period->setCalculatedDuration(averageSegmentDuration * segmentCount);
            }
        }
        
        // Setup my vector of SegmentURLs
        m_segmentList.resize(static_cast<unsigned int>(getSegmentInfoItem(SEGMENT_INFO_SEGMENT_COUNT)));
        unsigned int index = 0;
        for (nodeSegmentURL = node.findChild(constants::m_nodeNameSegmentURL); 
             !nodeSegmentURL.empty(); 
             nodeSegmentURL = nodeSegmentURL.nextSibling(constants::m_nodeNameSegmentURL)) {
                
            // Find the SegmentURL@media attribute
            porting::XMLAttribute attrMedia = nodeSegmentURL.findAttribute(constants::m_attrNameMedia);
            if (!attrMedia.empty()) {
                m_segmentList[index].m_media = attrMedia.valueAsString();
            }
            index++;
        }
    }

    // Retrieve the SegmentList.Initialization value if Any
    porting::XMLNode nodeInit = node.findChild(constants::m_nodeNameInitialization);
    if (!nodeInit.empty()) {
    	// Find the Initialization@sourceURL attribute
    	porting::XMLAttribute attrSourceURL = nodeInit.findAttribute(constants::m_attrNameSourceURL);
    	if (!attrSourceURL.empty()) {
    		m_initialization = attrSourceURL.valueAsString();
    		LOG_MESSAGE("[Init Segment] SegmentList initURL (SegmentList.Initialization): " + m_initialization.c_str());
    	}
    }
}

DashSegmentList::SegmentInfoType DashSegmentList::getType() const {
    return SEGMENT_INFO_LIST; 
}
    
const porting::vector<DashSegmentList::SegmentURL> &DashSegmentList::getSegmentUrlList() const {
    
    // Return my segmentURL list if there is any data in it, or if I don't have a parent SegmentInfo object
    return ((!m_segmentList.empty()) || 
            (getParentSegmentInfo().get() == 0) || 
            (getParentSegmentInfo()->getType() != SEGMENT_INFO_LIST) ) ? m_segmentList

        // Otherwise query my parent SegmentInfo
        : static_cast<const DashSegmentList*>(getParentSegmentInfo().get())->getSegmentUrlList();
}

porting::string DashSegmentList::generateURI(const SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string
    porting::string uri;

    //Get the segment url list
    const porting::vector<DashSegmentList::SegmentURL> &segmentList = getSegmentUrlList();

    // Check we have data to support this request
    if (segmentRequestInfo.segmentIndex < segmentList.size()) {
    
        // Get the URI at the correct index
        uri = segmentList[segmentRequestInfo.segmentIndex].m_media;
        
        // If the URI is not absolute then we need to add on the baseURL
        uri = Uri::concatenateURIs(segmentRequestInfo.baseUrl, uri);
    } else {
        LOG_ERROR("DashSegmentList - Unable to retrieve a segment uri for segment index " +
                  porting::lexical_cast<porting::string>(segmentRequestInfo.segmentIndex));
    }

    return uri;
}

porting::string DashSegmentList::generateInitURI(const SegmentRequestInfo &segmentRequestInfo) const {

    // Initialise the return string to empty
    porting::string uri;

    // Check if a segment initialization entry exists
    if (!m_initialization.empty()) {
        // Get the segment url list
        const porting::vector<DashSegmentList::SegmentURL> &segmentList = getSegmentUrlList();

        // Check we have data to support this request
        if (segmentRequestInfo.segmentIndex < segmentList.size()) {

            // Get the URI at the correct index
            uri = m_initialization.c_str();

            // If the URI is not absolute then we need to add on the baseURL
            uri = Uri::concatenateURIs(segmentRequestInfo.baseUrl, uri);
        } else {
            LOG_ERROR("DashSegmentList - Unable to retrieve the Initialization uri for segment index " +
                      porting::lexical_cast<porting::string>(segmentRequestInfo.segmentIndex));
        }
    }

    return uri;
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
