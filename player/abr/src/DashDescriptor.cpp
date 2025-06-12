/*
 * Copyright (c) 2015: NDS Limited 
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

// Class to support ISO/IEC 23009 properties -  Role, Accessibility, Viewpoint, Rating

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT


#include "DashAdaptationSet.h"
#include "DashDescriptor.h"
#include "AbrCommon.h"
#include "DashConstants.h"
#include "DashSegmentBase.h"
#include "PortableObjectsXML.h"

namespace abr {

namespace dash {


porting::map<porting::string, ABR_MEDIA_SELECTION_FLAGS> mapRoleDescriptor  = porting::map_list_of<porting::string, ABR_MEDIA_SELECTION_FLAGS>
(constants::attrRoleMain, ABR_MEDIA_SELECTION_DASH_MAIN)
(constants::attrRoleSupplementary, ABR_MEDIA_SELECTION_DASH_SUPPLEMENTARY)
(constants::attrRoleCommentary, ABR_MEDIA_SELECTION_DASH_COMMENTARY)
(constants::attrRoleAlternate, ABR_MEDIA_SELECTION_DASH_ALTERNATE)
(constants::attrRoleDub, ABR_MEDIA_SELECTION_DASH_DUB)
(constants::attrRoleCaption, ABR_MEDIA_SELECTION_DASH_CAPTION)
(constants::attrRoleSubtitle, ABR_MEDIA_SELECTION_DASH_SUBTITLE)
;

porting::map<porting::string, ABR_MEDIA_SELECTION_FLAGS> mapAccessibilityDescriptor  = porting::map_list_of<porting::string, ABR_MEDIA_SELECTION_FLAGS>
(constants::attrAccessibilityHardOfHearing, ABR_MEDIA_SELECTION_DASH_HARD_OF_HEARING)
;


DashDescriptor::DashDescriptor(const DashAdaptationSet * const dashAdaptationSet, const porting::XMLNode &nodeDescriptor):
DashCommon(nodeDescriptor),
    m_dashAdaptationSet(dashAdaptationSet){


    //Find the associated scheme Id Uri with the node
    m_schemeIdUri = nodeDescriptor.findAttribute(constants::attrNameDescriptorSchemeIdUri).valueAsString();

    // Find the associated "value" with the node
    m_value = nodeDescriptor.findAttribute(constants::attrNameDescriptorValue).valueAsString();	

   // Assign the optional "id"	if present in the node
   m_id = nodeDescriptor.findAttribute(constants::attrNameId).valueAsString();

}

porting::string DashDescriptor::getFullBaseURL() const {
    return m_dashAdaptationSet->getFullBaseURL() + m_baseURL;
}


const porting::string&  DashDescriptor::getSchemeIdUri  ()  const
{
    return m_schemeIdUri;
}


const porting::string&  DashDescriptor::getValue ()  const
{
    return m_value;
}


porting::uint32_t DashDescriptor::getMediaSelectionFlag() const {
    porting::uint32_t mediaFlag = 0;
    porting::map<porting::string, ABR_MEDIA_SELECTION_FLAGS>::const_iterator mapIter;

    if (m_schemeIdUri == "urn:mpeg:dash:role:2011" || m_schemeIdUri == "urn:mpeg:dash:role") {
        mapIter = mapRoleDescriptor.find(this->m_value);
        if (mapIter != mapRoleDescriptor.end()) {
            mediaFlag = mapIter->second;
        }
    } else if (m_schemeIdUri == "urn:tva:metadata:cs:AudioPurposeCS:2007") {
        mapIter = mapAccessibilityDescriptor.find(this->m_value);
        if (mapIter != mapAccessibilityDescriptor.end()) {
            mediaFlag = mapIter->second;
        }
    } else {
        LOG_WARNING("Unrecognised descriptor schemeIdUri");
    }

    return mediaFlag;
}


const porting::string& DashDescriptor::getId() const
{
    return m_id;
}

bool DashDescriptor::isValid() const {
    bool valid = true;

    if (m_schemeIdUri.empty() || m_value.empty()) {
        LOG_ERROR("DASH - Invalid  descriptor ");
        valid = false;
    }

    return valid;
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif
