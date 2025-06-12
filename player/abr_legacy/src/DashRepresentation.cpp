/*
 * Copyright (c) 2012: NDS Limited 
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

#include "DashRepresentation.h"
#include "AbrCommon.h"
#include "DashAdaptationSet.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashSegmentInfo.h"
#include "Uri.h"

namespace legacy_abr {

namespace dash {

DashRepresentation::DashRepresentation(const DashAdaptationSet *const dashAdaptationSet, const porting::XMLNode &nodeRepresentation) :
    DashCommon(nodeRepresentation),
    m_dashAdaptationSet(dashAdaptationSet) {

    // Find the representation id
    m_id = nodeRepresentation.findAttribute(constants::m_attrNameId).valueAsString();
    
    // Find the bandwidth (raw value represented in bps) and store it in the required units
    m_bandwidth = nodeRepresentation.findAttribute(constants::m_attrNameBandwidth).valueAsUint() / DashCommon::getBitrateMultiplier();

    //Find the width (common with AdaptationSet)
    m_width = getCommonAttribute(nodeRepresentation, constants::m_attrNameWidth).valueAsUint();
    
    // Find the height (common with AdaptationSet)
    m_height = getCommonAttribute(nodeRepresentation, constants::m_attrNameHeight).valueAsUint();
    
    // Build any segment info defined at this level
    m_dashSegmentInfo = DashSegmentInfo::factory(m_dashAdaptationSet->getPeriod(), nodeRepresentation, m_dashAdaptationSet->getSegmentInfo());
}

bool DashRepresentation::operator==(const RepresentationID &representationID) const {
    
    // Initialise the return value
    bool match = false;

    // Check if we match the criteria (ignoring empty values)
    if (representationID.m_id.empty() || representationID.m_id == m_id) {
        if (representationID.m_bandwidth == 0 || representationID.m_bandwidth == m_bandwidth) {
            match = true;
        }
    }

    return match;
}

unsigned int DashRepresentation::getSegmentCount() const {

    // Initialise the segment count
    unsigned int segmentCount = 0;

    // Find the segment info that is relevent to this representation
    const porting::shared_ptr<DashSegmentInfo> dashSegmentInfo = getSegmentInfo();

    // Ask it for the segment count
    if (dashSegmentInfo.get() != 0) {
        segmentCount += static_cast<unsigned int>(dashSegmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT));
    }

    return segmentCount;
}

porting::shared_ptr<DashSegmentInfo> DashRepresentation::getSegmentInfo() const {

    // If there is segment info at this level then return it - otherwise ask my parent AdaptationSet for it
    return (m_dashSegmentInfo.get() != 0) ? m_dashSegmentInfo : m_dashAdaptationSet->getSegmentInfo();
}

void DashRepresentation::getSubChannelDetails(DEPRECATED_ABR_SUBCHANNEL_DETAIL &subChannel) const {

    subChannel._bitrate = static_cast<unsigned int>(m_bandwidth);
    subChannel._horizontalRes = m_width;
    subChannel._verticalRes = m_height;
    subChannel._canBeSelected = subChannel._bitrate > 0 ? 1 : 0;
}

porting::XMLAttribute DashRepresentation::getCommonAttribute(const porting::XMLNode &nodeRepresentation, const porting::string &attrName) const {
    
    //Try to find this attribute at the representation level
    porting::XMLAttribute attr = nodeRepresentation.findAttribute(attrName);
    if (attr.empty()) {
        
        //It wasn't there so try to find it at the AdaptationSet level
        porting::XMLNode nodeAdaptationSet = nodeRepresentation.getParent();
        attr = nodeAdaptationSet.findAttribute(attrName);
    }

    return attr;
}

porting::shared_ptr<DashSegmentInfo> DashRepresentation::getSegmentInfo(SegmentRequestInfo &segmentRequestInfo) const {

    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);
    
    // Add my Representation data to the SegmentRequestInfo structure
    segmentRequestInfo.representationID = m_id;
    segmentRequestInfo.bandwidth = m_bandwidth;
    
    // Find the segment info that is relevant to this representation
    return getSegmentInfo();
}

porting::string DashRepresentation::getFullBaseURL() const {
    return m_dashAdaptationSet->getFullBaseURL() + m_baseURL;
}

void DashRepresentation::populateDashDoc(porting::XMLNode &adaptationSet) const {

    // Add a node corresponding to this representation
    porting::XMLNode representation = adaptationSet.appendChild(constants::m_nodeNameRepresentation);

    // Add my mandatory attributes
    representation.appendAttribute(constants::m_attrNameId).setValue(m_id);
    representation.appendAttribute(constants::m_attrNameBandwidth).setValue(m_bandwidth * DashCommon::getBitrateMultiplier()); // convert back to bps
    
    // Add my optional attributes
    if (m_width > 0) {
        representation.appendAttribute(constants::m_attrNameWidth).setValue(m_width);
    }
    if (m_height > 0) {
        representation.appendAttribute(constants::m_attrNameHeight).setValue(m_height);
    }

    // Generate a SegmentList for this representation
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfo();
    if (segmentInfo.get() != 0) {
        
        // Populate a SegmentRequestInfo object so we can generate the url for each segment
        SegmentRequestInfo sri;
        sri.bandwidth = m_bandwidth;
        sri.baseUrl = getFullBaseURL();
        sri.representationID = m_id;
        
        // Generate the SegmentList
        porting::XMLNode segmentList = representation.appendChild(constants::m_nodeNameSegmentList);
        segmentInfo->populateDashDocWithSegmentList(segmentList, sri);
    } else {
        LOG_ERROR("DASH - Unable to generate SegmentList");
    }
}

bool DashRepresentation::isValid() const {
    bool valid = true;

    if (!m_bandwidth) {
        LOG_ERROR("DASH - Invalid Representation [ " +
                  m_id +
                  " ]: No bandwidth specified");
        valid = false;
    }

    if (m_id.empty()) {
        LOG_ERROR("DASH - Invalid Representation : No ID specified");
        valid = false;
    }

    return valid;
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
