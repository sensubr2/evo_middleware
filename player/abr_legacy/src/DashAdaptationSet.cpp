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

#include "DashAdaptationSet.h"
#include "AbrCommon.h"
#include "DashConstants.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "PortableObjectsXML.h"
#include "Uri.h"

namespace legacy_abr {

namespace dash {

DashAdaptationSet::DashAdaptationSet(DashPeriod *const dashPeriod, const porting::XMLNode &nodeAdaptationSet) :
    DashCommon(nodeAdaptationSet),
    m_dashPeriod(dashPeriod) {

    // Find my role and identifying attributes
    populateAttributes(nodeAdaptationSet);
    
    // Build any segment info defined at this level
    m_dashSegmentInfo = DashSegmentInfo::factory(m_dashPeriod, nodeAdaptationSet, m_dashPeriod->getSegmentInfo());

    // Walk through all the Representation elements
    for (porting::XMLNode nodeRepresentation = nodeAdaptationSet.findChild(constants::m_nodeNameRepresentation); 
        !nodeRepresentation.empty(); 
        nodeRepresentation = nodeRepresentation.nextSibling(constants::m_nodeNameRepresentation)) {

        // Add a representation of this Representation
        porting::shared_ptr<DashRepresentation> representation(new DashRepresentation(this, nodeRepresentation));
        if (representation->isValid()) {
            m_representations.push_back(representation);
        }
        else {
            LOG_ERROR("DASH - Invalid Representation");
        }
    }
}

DashAdaptationSet::DashAdaptationSet(const porting::XMLNode &nodeAdaptationSet) :
    m_dashPeriod(0) {
    populateAttributes(nodeAdaptationSet);
}

bool DashAdaptationSet::operator==(const DashAdaptationSetID &adaptationSetID) const {
    
    // Initialise the return value
    bool match = false;

    // Check if we match the criteria (ignoring empty values)
    //
    // The idea is that the supplied DashAdaptationSetID is populated with only those values that are of interest.
    // Therefore if you wished to find the AdaptationSet that belonged to the role "commentary" and the language "english"
    // You would populate DashAdaptationSetID.role & DashAdaptationSetID.lang and leave the other two fields empty.
    //
    if (adaptationSetID.m_role.empty() || adaptationSetID.m_role == m_role) {
        if (adaptationSetID.m_id.empty() || adaptationSetID.m_id == m_id) {
            if (adaptationSetID.m_contentType.empty() || adaptationSetID.m_contentType == m_contentType) {
                if (adaptationSetID.m_lang.empty() || adaptationSetID.m_lang == m_lang) {
                    match = true;
                }
            }
        }
    }

    return match;
}

const porting::string &DashAdaptationSet::getRole() const { 
    return m_role; 
} 
    
DashPeriod *const DashAdaptationSet::getPeriod() const { 
    return m_dashPeriod; 
}

void DashAdaptationSet::getFullSubChannelDetails(porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> &subChanCollection) const {

    // Walk through all representations
    for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end(); ++iter) { 
        
        //Fill in the subchannel setails
        DEPRECATED_ABR_SUBCHANNEL_DETAIL theChannel;
        (*iter)->getSubChannelDetails(theChannel);

        // Add the channel
        if (theChannel._canBeSelected) {
            subChanCollection.push_back(theChannel);
        }
    }
}

porting::shared_ptr<DashSegmentInfo> DashAdaptationSet::getSegmentInfo() const {

    // If there is segment info at this level then return it - otherwise ask my parent period for it
    return (m_dashSegmentInfo.get() != 0) ? m_dashSegmentInfo : m_dashPeriod->getSegmentInfo();
}

porting::shared_ptr<DashSegmentInfo> DashAdaptationSet::getSegmentInfo(const RepresentationID &representationID, SegmentRequestInfo &segmentRequestInfo) const {

    //Initialise the return pointer
    porting::shared_ptr<DashSegmentInfo> segmentInfo;
    
    // Add my base URL to the base URL in the SegmentRequestInfo structure
    segmentRequestInfo.baseUrl = Uri::concatenateURIs(segmentRequestInfo.baseUrl, m_baseURL);
    
    //Find a matching representation
    for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end() && segmentInfo.get() == 0; ++iter) { 
        if (**iter == representationID) {
    
            //Ask the Representation for the SegmentInfo
            segmentInfo = (*iter)->getSegmentInfo(segmentRequestInfo);
        }
    }

    return segmentInfo;
}

porting::string DashAdaptationSet::getFullBaseURL() const {
    return m_dashPeriod->getFullBaseURL() + m_baseURL;
}

void DashAdaptationSet::populateDashDoc(porting::XMLNode &parentNode) const {

    // Add a node corresponding to this adaptation set
    porting::XMLNode adaptationSet = parentNode.appendChild(constants::m_nodeNameAdaptationSet);

    // Add a role element
    if (!m_role.empty()) {
        adaptationSet.appendChild(constants::m_nodeNameRole).setValue(m_role);
    }

    // Add my attributes
    if (!m_id.empty()) {
        adaptationSet.appendAttribute(constants::m_attrNameId).setValue(m_id);
    }
    if (!m_contentType.empty()) {
        adaptationSet.appendAttribute(constants::m_attrNameContentType).setValue(m_contentType);
    }
    if (!m_lang.empty()) {
        adaptationSet.appendAttribute(constants::m_attrNameLang).setValue(m_lang);
    }

    // Find the segment information relevent to my first representation
    porting::shared_ptr<DashSegmentInfo> segmentInfo = (*m_representations.begin())->getSegmentInfo();
    if (segmentInfo.get() != 0) {

        //Generate a SegmentTimeline node under this AdaptationSet
        porting::XMLNode segmentList = adaptationSet.appendChild(constants::m_nodeNameSegmentList);
        segmentInfo->populateDashDocWithSegmentTimeline(segmentList);

        // Walk through all my representations
        for (RepresentationIter iter = m_representations.begin(); iter != m_representations.end(); ++iter) {

            // Populate the DASH doc with their info
            (*iter)->populateDashDoc(adaptationSet);
        }
    } else {
        LOG_ERROR("DASH - Unable to generate SegmentList");
    }

}

bool DashAdaptationSet::isValid() const {
    return !m_representations.empty();
}

void DashAdaptationSet::populateAttributes(const porting::XMLNode &nodeAdaptationSet) {

    // Find my role if specified
    porting::XMLNode nodeRole = nodeAdaptationSet.findChild(constants::m_nodeNameRole);
    if (!nodeRole.empty()) {
        m_role = nodeRole.getChildValue();
    }
    
    // Find AdaptationSet@id
    m_id = nodeAdaptationSet.findAttribute(constants::m_attrNameId).valueAsString();
    
    // Find AdaptationSet@group
    m_contentType = nodeAdaptationSet.findAttribute(constants::m_attrNameContentType).valueAsString();
    
    // Find AdaptationSet@lang
    m_lang = nodeAdaptationSet.findAttribute(constants::m_attrNameLang).valueAsString();
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
