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

#include "DashPeriod.h"
#include "AbrCommon.h"
#include "DashAdaptationSet.h"
#include "DashConstants.h"
#include "DashFileParser.h"
#include "DashMPD.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "PortableObjectsXML.h"
#include "Uri.h"

namespace legacy_abr {

namespace dash {

DashPeriod::DashPeriod(const DashMPD &dashMPD, const porting::XMLNode &nodePeriod) :
    DashCommon(nodePeriod),
    m_dashMPD(dashMPD) {

    // Find the duration attribute
    porting::XMLAttribute attr = nodePeriod.findAttribute(constants::m_attrNameDuration);
    if (!attr.empty()) {
        m_duration = porting::xsdDurationTouint64_t(attr.valueAsString(), constants::m_durationTimescale);
    }
        
    // Build any segment info defined at this level
    porting::shared_ptr<DashSegmentInfo> nullSegmentInfo;
    m_dashSegmentInfo = DashSegmentInfo::factory(this, nodePeriod, nullSegmentInfo);

    // Walk through all the AdaptationSet elements
    for (porting::XMLNode nodeAdaptationSet = nodePeriod.findChild(constants::m_nodeNameAdaptationSet); 
        !nodeAdaptationSet.empty(); 
        nodeAdaptationSet = nodeAdaptationSet.nextSibling(constants::m_nodeNameAdaptationSet)) {

        // Add a representation of this period
        porting::shared_ptr<DashAdaptationSet> adaptationSet(new DashAdaptationSet(this, nodeAdaptationSet));
        if (adaptationSet->isValid()) {
            m_adaptationSets.push_back(adaptationSet);
        }
        else {
            LOG_ERROR("DASH - Invalid AdaptationSet");
        }
    }
}

porting::shared_ptr<DashSegmentInfo> DashPeriod::getSegmentInfo() const { 
    return m_dashSegmentInfo; 
}
    
void DashPeriod::setCalculatedDuration(const porting::uint64_t duration) { 
    m_calculatedDuration = duration; 
}

porting::uint64_t DashPeriod::getDuration() const {
    
    // Initialise the return value
    porting::uint64_t duration = 0;

    // Use my Period@duration attribute if available
    if (m_duration) {
        duration = m_duration;
    } else if (m_calculatedDuration) {
        // Otherwise use the calculated duration if available
        duration = m_calculatedDuration;
    } else {
        // We should never get to this situation - so log an error and fall back to the MPD@mediaPresentationDuration attribute
        LOG_ERROR("DASH - Unable to find or calculate the period duration. Falling back to MPD@mediaPresentationDuration");
        duration = m_dashMPD.getMediaPresentationDuration();
    }

    return duration;
}

unsigned int DashPeriod::getAdaptationSetIndex(const DashAdaptationSetID &adaptationSetID) const {

    //Initialise the return value
    unsigned int adaptationSetIndex = 0;

    // Find a matching AdaptationSet
    bool found = false;
    for (size_t i = 0; i < m_adaptationSets.size() && !found; i++) {
        if (*m_adaptationSets[i] == adaptationSetID) {
            adaptationSetIndex = i;
            found = true;
        }
    }
    
    return adaptationSetIndex;
}

unsigned int DashPeriod::getSegmentCount(const DashAdaptationSetID &adaptationSetID) const {

    // Initialise the return value
    unsigned int segmentCount = 0;
    
    // Get the segment count from an appropriate SegmentInfo object
    RepresentationID representationID;
    SegmentRequestInfo segmentRequestInfo;
    porting::shared_ptr<DashSegmentInfo> segmentInfo = getSegmentInfo(adaptationSetID, representationID, segmentRequestInfo);
    if (segmentInfo.get() != 0) {
        segmentCount = static_cast<unsigned int>(segmentInfo->getSegmentInfoItem(DashSegmentInfo::SEGMENT_INFO_SEGMENT_COUNT));
    }

    return segmentCount;
}

void DashPeriod::getFullSubChannelDetails(const DashAdaptationSetID &adaptationSetID, porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    // Fill the sub channel details from the appropriate AdaptationSet
    if (!m_adaptationSets.empty()) {
        m_adaptationSets[getAdaptationSetIndex(adaptationSetID)]->getFullSubChannelDetails(subChanCollection);
    }
}

porting::shared_ptr<DashSegmentInfo> DashPeriod::getSegmentInfo(const DashAdaptationSetID &adaptationSetID, const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const {

    //Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;
    
    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);
    
    // Get the SegmentInfo from the appropriate AdaptationSet
    if (!m_adaptationSets.empty()) {
        segmentInfo = m_adaptationSets[getAdaptationSetIndex(adaptationSetID)]->getSegmentInfo(representationID, segmentRequestInfo);
    }

    return segmentInfo;
}

unsigned long DashPeriod::getSegmentIndexForSeekPosition(const DashAdaptationSetID &adaptationSetID, const porting::uint64_t seekPos) const {

    //Initialise the return value
    unsigned long segmentIndex = 0;

    // Sanity check
    if (!m_adaptationSets.empty()) {
        
        // Any Representation will do because they should all contain segments of identical duration
        RepresentationID representationID;

        // Find the relevent SegmentInfo object
        SegmentRequestInfo segmentRequestInfo;
        porting::shared_ptr<DashSegmentInfo> segmentInfo = m_adaptationSets[getAdaptationSetIndex(adaptationSetID)]->getSegmentInfo(representationID, segmentRequestInfo);
        if (segmentInfo.get() != 0) {

            //Get it to work out which segment corresponds to this seek position
            segmentIndex = segmentInfo->getSegmentIndexForSeekPosition(seekPos);
        }
    }

    return segmentIndex;
}

porting::uint64_t DashPeriod::getDurationToSegmentIndex(const DashAdaptationSetID &adaptationSetID, const unsigned int segmentIndex) const {
    
    //Initialise the return value
    porting::uint64_t duration = 0;
    
    // Sanity check
    if (!m_adaptationSets.empty()) {
        
        // Any Representation will do because they should all contain segments of identical duration
        RepresentationID representationID;

        // Find the relevent SegmentInfo object
        SegmentRequestInfo segmentRequestInfo;
        porting::shared_ptr<DashSegmentInfo> segmentInfo = m_adaptationSets[getAdaptationSetIndex(adaptationSetID)]->getSegmentInfo(representationID, segmentRequestInfo);
        if (segmentInfo.get() != 0) {

            //Get it to work out the duration to the specified segment
            duration = segmentInfo->getDurationToSegmentIndex(segmentIndex);
        }
    }

    return duration;
}

porting::string DashPeriod::getFullBaseURL() const {
    return m_dashMPD.getFullBaseURL() + m_baseURL;
}

void DashPeriod::populateDashDoc(porting::XMLNode &mpd) const {

    // Add a node corresponding to this period
    porting::XMLNode period = mpd.appendChild(constants::m_nodeNamePeriod);

    //Walk through all my adaptation sets
    for (AdaptationSetIter iter = m_adaptationSets.begin(); iter != m_adaptationSets.end(); ++iter) {
        (*iter)->populateDashDoc(period);
    }
}

bool DashPeriod::isValid() const {
    return !m_adaptationSets.empty();
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
