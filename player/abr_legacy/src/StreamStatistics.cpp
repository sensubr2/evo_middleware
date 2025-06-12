/*
 * Copyright (c) 2011: NDS Limited 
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
#include "AbrCommon.h"

#include "SegmentCount.h"
#include "ConsumerCallback.h"
#include "StreamStatistics.h"

namespace legacy_abr {


StreamStatistics::StreamStatistics() {
    memset(&m_feedback, 0, sizeof(DEPRECATED_ABR_FEEDBACK_DETAIL));
}

void StreamStatistics::setBufferDuration(const DurationMs duration) {
    if(m_feedback._bufferDuration != static_cast<unsigned long>(duration)) {
        LOG_LOW("StreamStatistics::setBufferDuration = " + porting::lexical_cast<porting::string>(duration));
        m_feedback._bufferDuration = static_cast<unsigned long>(duration);
    }
}

DurationMs StreamStatistics::getBufferDuration() const {
    return static_cast<DurationMs>(m_feedback._bufferDuration);
}

void StreamStatistics::adjustBufferLevel(const long adjustment) {
    m_feedback._bufferLevelBytes += adjustment;

}

void StreamStatistics::setLastSegmentBitrate(const BitsPerSecond bitrate) {
    m_feedback._downloadedChunkBitrate = static_cast<unsigned long>(bitrate);
}

void StreamStatistics::setObservedBitrate(const BitsPerSecond bitrate) {
    m_feedback._observedBitrate = static_cast<unsigned long>(bitrate);
}

void StreamStatistics::setCurrentSegmentId(const unsigned long currentSegmentId, const legacy_iso13818_1::PCR &firstPcrInSegment) {
    if (currentSegmentId != SegmentCount::LAST_SEGMENT_NOT_SET) {
        m_currentSegmentId = currentSegmentId;
        m_firstPcrInSegment = firstPcrInSegment;
    }
}

void StreamStatistics::setCurrentSegmentId(const unsigned long currentSegmentId) {
    if (currentSegmentId != SegmentCount::LAST_SEGMENT_NOT_SET) {
        m_currentSegmentId = currentSegmentId;
    }
}

unsigned long StreamStatistics::getCurrentSegmentId() const {
    return m_currentSegmentId;
}

void StreamStatistics::getCurrentPlaybackPosition(unsigned long &currentSegmentId, legacy_iso13818_1::PCR &firstPcrInSegment) const {
    currentSegmentId = m_currentSegmentId;
    firstPcrInSegment = m_firstPcrInSegment;
}

void StreamStatistics::setActiveUri(const porting::string &uriString) {
    m_activeSubchannelUri = uriString;
}

void StreamStatistics::addUpdaterFunctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor){

    UpdateFuctorsList::iterator findIter = porting::find(m_updaterFunctors.begin(), m_updaterFunctors.end(), updaterFunctor);
    bool find = findIter !=m_updaterFunctors.end() ;

    if (!find){
        updaterFunctor->setStreamStatistics(this);
        m_updaterFunctors.push_back(updaterFunctor);
    }
}

bool StreamStatistics::removeUpdaterFuctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor){

   UpdateFuctorsList::iterator findIter = porting::find(m_updaterFunctors.begin(), m_updaterFunctors.end(), updaterFunctor);
   bool find = findIter !=m_updaterFunctors.end() ;
   if (find){
        m_updaterFunctors.erase(findIter);
   }
   return find;
}


void StreamStatistics::exposeStats(ConsumerStatusCallback *c){
    for (UpdateFuctorsList::iterator it = m_updaterFunctors.begin(); it != m_updaterFunctors.end();++it){
        if (it->get() != NULL) {
            (*(*it))(m_feedback);
        }
    }

    // assemble the active playlist URI list
    // this will need expanding when multiple streams are implemented
    DEPRECATED_ABR_FEEDBACK_URI feedBackUri;
    feedBackUri.nextUriSource = NULL; // just this single entry in the list for now
    feedBackUri.streamID = 0; // this is always zero for transport stream encapsulated data
    feedBackUri.uri = m_activeSubchannelUri.c_str();

    m_feedback._activePlaylistUriList = &feedBackUri;

    c->handleStatistics(m_feedback);
}

void StreamStatistics::reset(ConsumerStatusCallback *const c) {
    memset(&m_feedback, 0, sizeof(DEPRECATED_ABR_FEEDBACK_DETAIL));
    c->handleStatistics(m_feedback);
}


} // namespace legacy_abr
