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

namespace abr {

namespace dash {
    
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
    porting::XMLNode nodeBaseURL = dashNode.findChild(constants::nodeNameBaseURL, constants::xmlns, porting::XmlNsCaseInsensitive);
    if (!nodeBaseURL.empty()) {
        m_baseURL = nodeBaseURL.getChildValue();
    }
}

/// Associate DashAdaptationSetKey, period id and stream id.
DashStreamAssociation::DashStreamAssociation(DashAdaptationSetKey &key, const porting::string &periodId,
                                             unsigned short streamId)
    : m_key(key), m_periodId(periodId), m_streamId(streamId) {}

void DashStreamAssociation::update(DashAdaptationSetKey &key, const porting::string &periodId) {
    m_key = key;
    m_periodId = periodId;
}

porting::string DashStreamAssociation::toString() const {
    return "(" + m_key.toString() + ", pid='" + m_periodId + "', sid=" + porting::lexical_cast<porting::string>(m_streamId) + ")";
}

DashStreamIdMap::DashStreamIdMap() {
    // TODO: Group the stream ids to ranges for A/V/S
    stream_id_sequence = 0;
}

/// Identify and/or create bucket holding similar adaptation set to stream id associations.
// makes sense only given a period id.
unsigned short DashStreamIdMap::addAdaptationSet(DashAdaptationSetKey& k, porting::string periodId, DashStreamIdMap *refPassMap) {
    unsigned short rc = 0xFFFF;

    StreamKeyToId::iterator group = m_keyToId.find(k);
    if (group == m_keyToId.end()) {
        LOG_LOW("Not Found : " + k.toString() + ", adding.");
        rc = stream_id_sequence;
        stream_id_sequence ++;
        porting::vector<DashStreamAssociation> v = porting::list_of<DashStreamAssociation>(DashStreamAssociation(k, periodId, rc));
        m_keyToId.insert(porting::make_pair(k, v));
    } else {
        StreamGroup::iterator cursor = group->second.end();
        // Find an entry from previous period with or without exact flags match.
        for (StreamGroup::iterator i=group->second.begin(); i!=group->second.end(); i++) {
            if (periodId != i->m_periodId) {
                if (i->m_key.m_flags == k.m_flags) {
                    cursor = i;
                    break;
                } else if (cursor == group->second.end()) {
                    cursor = i;
                } else {
                    // Already have cursor pointing at entry with non-matching flags.
                }
            }
        }
        // If reference mapper is provided use that to avoid fitting the key into a non-exact match if an exact
        // match is coming down the line.
        if ((cursor != group->second.end()) && refPassMap) {
            if (cursor->m_key.m_flags != k.m_flags) { // Non exact match
                StreamKeyToId::iterator refGroup = refPassMap->m_keyToId.find(k);
                if (refGroup != refPassMap->m_keyToId.end()) {
                    for (StreamGroup::iterator i = refGroup->second.begin(); i != refGroup->second.end(); i++) {
                        if (cursor->m_key.m_flags == i->m_key.m_flags) {
                            // Prevent replacement if refPassMap indicates a specific
                            // one might be coming.
                            cursor = group->second.end();
                            LOG_LOW("Not collapsing.");
                            break;
                        }
                    }
                }
            }
        }

        if (cursor != group->second.end()) {
            // Found an entry from diff period worthy of replacement.
            rc = cursor->m_streamId;
            cursor->update(k, periodId);
        } else {
            // If there is any entry it will have same period id, So check if the adaptation
            // set id matches - if yes its a duplicate. Diff asid entry is added later.
            for (StreamGroup::iterator i = group->second.begin(); i != group->second.end(); i++) {
                if ((periodId == i->m_periodId) && (k.m_id == i->m_key.m_id)) {
                    rc = i->m_streamId;
                    break;
                }
            }
        }

        // So, if neither entry old period has been replaced nor its a duplicate (same asid)
        // its another stream with only asid differentiating it.
        if (rc == 0xFFFF) {
            rc = stream_id_sequence;
            stream_id_sequence ++;
            group->second.push_back(DashStreamAssociation(k, periodId, rc));
        }
    }

    LOG_LOW("DashStreamIdMap::addAdaptationSet: k=" + k.toString() + ", periodId = " + periodId + " -> " + porting::lexical_cast<porting::string>(rc));

    return rc;
}

unsigned short DashStreamIdMap::keyToStreamId(DashAdaptationSetKey &k, porting::string periodId) {
    StreamKeyToId::iterator group = m_keyToId.find(k);
    if (group != m_keyToId.end()) {
        for (StreamGroup::iterator i=group->second.begin(); i!=group->second.end(); i++) {
            if ((periodId == i->m_periodId) && (i->m_key.m_id == k.m_id)) {
                return i->m_streamId;
            }
        }
    }
    return 0xFFFF;
}

/// From the forward map make a simple map of stream ids to adaptation set keys.
int DashStreamIdMap::makeStreamIdToKeyMap(porting::string periodId) {
    int invertedCount = 0;
    m_idToKey.clear();
    for (StreamKeyToId::const_iterator i = m_keyToId.begin(); i != m_keyToId.end(); i++) {
        for (StreamGroup::const_iterator j = i->second.begin(); j != i->second.end(); j++) {
            if (j->m_periodId == periodId) {
                m_idToKey.insert(porting::make_pair(j->m_streamId, j->m_key));
                invertedCount ++;
            }
        }
    }
    return invertedCount;
}

void DashStreamIdMap::showKeyToId(const porting::string &logPrefix) {
#ifdef ABR_ENABLE_LOGGING
    for(abr::dash::DashStreamIdMap::StreamKeyToId::const_iterator i=m_keyToId.begin(); i!= m_keyToId.end(); i++) {
        LOG_LOW(logPrefix + ": key=" + i->first.toString(true));
        for (abr::dash::DashStreamIdMap::StreamGroup::const_iterator j=i->second.begin(); j != i->second.end(); j++)
        {
            LOG_LOW(logPrefix +":     " + j->toString());
        }
    }
#endif
}

void DashStreamIdMap::showIdToKey(const porting::string &logPrefix) {
#ifdef ABR_ENABLE_LOGGING
    for(abr::dash::DashStreamIdMap::StreamIdToKey::const_iterator i=m_idToKey.begin(); i!= m_idToKey.end(); i++) {
        LOG_LOW(logPrefix + ": id=" + porting::lexical_cast<porting::string>(i->first) + " -> " + i->second.toString());
    }
#endif
}

} // namespace dash

} // namespace abr // LCOV_EXCL_LINE

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT
