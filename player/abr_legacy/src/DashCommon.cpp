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

#include "DashCommon.h"
#include "DashConstants.h"
#include "PortableObjectsXML.h"

namespace legacy_abr {

namespace dash {

const unsigned int DashCommon::m_bitrateMultiplier = 1000;

DashCommon::DashCommon() {
}

DashCommon::DashCommon(const porting::XMLNode &dashNode) {
    populateBaseURL(dashNode);
}

const porting::string &DashCommon::getBaseURL() const { 
    return m_baseURL; 
}

void DashCommon::populateBaseURL(const porting::XMLNode &dashNode) {

    // Attempt to find a BaseURL child element
    porting::XMLNode nodeBaseURL = dashNode.findChild(constants::m_nodeNameBaseURL);
    if (!nodeBaseURL.empty()) {
        m_baseURL = nodeBaseURL.getChildValue();
    }
}

unsigned int DashCommon::getBitrateMultiplier() {
    return m_bitrateMultiplier;
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
