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

namespace abr {

namespace dash {

DashRepresentation::DashRepresentation(const DashAdaptationSet *const dashAdaptationSet, const porting::XMLNode &nodeRepresentation) :
    DashCommon(nodeRepresentation),
    m_dashAdaptationSet(dashAdaptationSet) {

    // Find the representation id
    m_id = nodeRepresentation.findAttribute(constants::attrNameId).valueAsString();
    
    // Find the bandwidth (raw value represented in bps) and store it in the required units
    m_bandwidth = nodeRepresentation.findAttribute(constants::attrNameBandwidth).valueAsUint();

    //Find the associated codecs information
    m_codecs = getCommonAttribute(nodeRepresentation, constants::attrNameCodecs).valueAsString();

    // Find the mimeType (common with AdaptationSet)
    m_mimeType = getCommonAttribute(nodeRepresentation, constants::attrNameMimeType).valueAsString();

    //Find the width (common with AdaptationSet)
    m_width = getCommonAttribute(nodeRepresentation, constants::attrNameWidth).valueAsUint();
    
    // Find the height (common with AdaptationSet)
    m_height = getCommonAttribute(nodeRepresentation, constants::attrNameHeight).valueAsUint();

    
    // Build any segment info defined at this level
    // Only pass status of availability of segment list/template/base for parent level (adaptation set and period here.
    m_dashSegmentInfo = DashSegmentInfo::factory(m_dashAdaptationSet->getPeriod(), nodeRepresentation, m_dashAdaptationSet->getSegmentInfo(), m_dashAdaptationSet->checkIfSegmentInfoAvailable());
}

void DashRepresentation::align(porting::shared_ptr<DashRepresentation> tbdRepresentation) {
    if (m_dashSegmentInfo.get()) {
        m_dashSegmentInfo->align(tbdRepresentation->m_dashSegmentInfo);
    }
}

bool DashRepresentation::operator==(const RepresentationID &representationID) const {
    
    // Initialise the return value
    bool match = false;

    // Check if we match the criteria (ignoring empty values)
    if (representationID.m_id.empty() || representationID.m_id == m_id) {
        if (representationID.m_bandwidth == 0 || representationID.m_bandwidth == m_bandwidth) {
            if (representationID.m_pixelCount == 0 || representationID.m_pixelCount == getPixelCount()) {
                if (representationID.m_codecs.empty() || representationID.m_codecs == getCodec()) {
                    match = true;
                }
            }
        }
    }

    return match;
}

RepresentationID DashRepresentation::getMatchingId() const {
    RepresentationID representationID;
    representationID.m_id = m_id;
    representationID.m_bandwidth = m_bandwidth;
    representationID.m_pixelCount = getPixelCount();
    representationID.m_internalId = getInternalId();
    representationID.m_codecs = getCodec();
    return representationID;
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

const porting::string &DashRepresentation::getMimeType() const {
    return m_mimeType;
}

porting::shared_ptr<DashSegmentInfo> DashRepresentation::getSegmentInfo() const {

    // If there is segment info at this level then return it - otherwise ask my parent AdaptationSet for it
    return (m_dashSegmentInfo.get() != 0 && m_dashSegmentInfo->isValid()) ? m_dashSegmentInfo : m_dashAdaptationSet->getSegmentInfo();
}

void DashRepresentation::getSubChannelDetails(ABR_SUBCHANNEL_DETAIL &subChannel) const {

    subChannel._bitrate = static_cast<unsigned long>(m_bandwidth / 1000);
    subChannel._horizontalRes = m_width;
    subChannel._verticalRes = m_height;
    subChannel._canBeSelected = subChannel._bitrate > 0 ? USE_SUBCHANNEL : IGNORE_SUBCHANNEL;
    subChannel._name = m_id.c_str();
    subChannel._bitrateBps = static_cast<abr_uint64_t>(m_bandwidth);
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
    segmentRequestInfo.codecs = m_codecs;
    segmentRequestInfo.bandwidth = m_bandwidth;
    
    // Find the segment info that is relevant to this representation
    return getSegmentInfo();
}

porting::string DashRepresentation::getFullBaseURL() const {
    return m_dashAdaptationSet->getFullBaseURL() + m_baseURL;
}

porting::string DashRepresentation::getCodec() const {
    return m_codecs;
}

bool DashRepresentation::isValid() const {
    bool valid = true;

    if (m_id.empty()) {
        LOG_ERROR("DASH - Invalid Representation : No ID specified");
        valid = false;
    } else {
        if (!m_bandwidth) {
            LOG_ERROR("DASH - Invalid Representation [ " +
                m_id +
                " ]: No bandwidth specified");
            valid = false;
        }
    }

    return valid;
}

uint64_t DashRepresentation::getBitrate() const {
    return m_bandwidth;
}

uint64_t DashRepresentation::getPixelCount() const {
    return m_width * m_height;
}

void DashRepresentation::assignInternalId(int id) {
    m_internalId = id;
}

int DashRepresentation::getInternalId() const {
    return m_internalId;
}

GhostRepresentation::GhostRepresentation(const DashRepresentation& representation) {
    m_id = representation.m_id;
    m_bandwidth = representation.m_bandwidth;
    m_codecs = representation.m_codecs;
    m_width = representation.m_width;
    m_height = representation.m_height;
    m_mimeType = representation.m_mimeType;
    m_dashSegmentInfo.reset(new GhostSegmentInfo);
    porting::shared_ptr<DashSegmentInfo> segmentInfo = representation.getSegmentInfo();
    if(segmentInfo) {
        m_dashSegmentInfo->m_averageSegmentDuration = segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_AVERAGE_DURATION);
        m_dashSegmentInfo->m_startNumber = segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_START_NUMBER);
        m_dashSegmentInfo->m_timescale = segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_TIMESCALE);
        m_dashSegmentInfo->m_segmentCount = segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT);
    }
    LOG_LOW("New GhostRepresentation: segment count = " + porting::lexical_cast<porting::string>(m_dashSegmentInfo->m_segmentCount));
}

void GhostRepresentation::copyDetailsFromRepresentation(const DashRepresentation& representation) {
    porting::shared_ptr<DashSegmentInfo> segmentInfo = representation.getSegmentInfo();
    if(segmentInfo) {
        m_dashSegmentInfo->m_segmentCount += segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT);
    }
    LOG_LOW("Extended GhostRepresentation: segment count = " + porting::lexical_cast<porting::string>(m_dashSegmentInfo->m_segmentCount));
}

void GhostRepresentation::copyDetailsFromRepresentation(const GhostRepresentation& ghostRepresentation) {
    porting::shared_ptr<GhostSegmentInfo> segmentInfo = ghostRepresentation.m_dashSegmentInfo;
    if (segmentInfo) {
        m_dashSegmentInfo->m_segmentCount += segmentInfo->m_segmentCount;
    }
    LOG_LOW("Extended GhostRepresentation: segment count = " + porting::lexical_cast<porting::string>(m_dashSegmentInfo->m_segmentCount));
}

bool GhostRepresentation::operator==(const RepresentationID &representationID) const {

    // Initialise the return value
    bool match = false;

    // Check if we match the criteria (ignoring empty values)
    if (representationID.m_bandwidth == 0 || representationID.m_bandwidth == m_bandwidth) {
        match = true;
    }

    return match;
}

unsigned int GhostRepresentation::getSegmentCount() const {
    return m_dashSegmentInfo->getSegmentCount();
}

porting::shared_ptr<GhostSegmentInfo> GhostRepresentation::getSegmentInfo() const {
    return m_dashSegmentInfo;
}

uint64_t GhostRepresentation::getBitrate() const {
    return m_bandwidth;
}

RepresentationID GhostRepresentation::getMatchingId() const {
    RepresentationID representationID;
    representationID.m_id = m_id;
    representationID.m_bandwidth = m_bandwidth;
    return representationID;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
