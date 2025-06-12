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
#ifndef GROUPEDSEGMENTLISTINLINE_H
#define GROUPEDSEGMENTLISTINLINE_H

#include "GroupedSegmentList.h"

namespace abr {

class Chunk;

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator GroupedSegmentList<SegmentType>::begin() {
    return typename GroupedSegmentList<SegmentType>::iterator(*this, m_gopList.begin(), m_gopList.empty() ? typename GroupedSegmentList<SegmentType>::SegmentListType::iterator() : m_gopList.front().begin());
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::const_iterator GroupedSegmentList<SegmentType>::begin() const {
    return const_cast<GroupedSegmentList<SegmentType> *>(this)->begin();
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator GroupedSegmentList<SegmentType>::end() {
    return typename GroupedSegmentList<SegmentType>::iterator(*this, m_gopList.end(), typename GroupedSegmentList<SegmentType>::SegmentListType::iterator());
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::const_iterator GroupedSegmentList<SegmentType>::end() const {
    return const_cast<GroupedSegmentList<SegmentType> *>(this)->end();
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::reverse_iterator GroupedSegmentList<SegmentType>::rbegin() {
    return typename GroupedSegmentList<SegmentType>::reverse_iterator(*this, m_gopList.rbegin(), m_gopList.empty() ? typename GroupedSegmentList<SegmentType>::SegmentListType::reverse_iterator() : m_gopList.back().rbegin());
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::reverse_iterator GroupedSegmentList<SegmentType>::rend() {
    return typename GroupedSegmentList<SegmentType>::reverse_iterator(*this, m_gopList.rend(), m_gopList.empty() ? typename GroupedSegmentList<SegmentType>::SegmentListType::reverse_iterator() : m_gopList.front().rend());
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::pop_front() {
    m_gopList.front().pop_front();
    if (m_gopList.front().empty()) {
        discardGop(false /* Discard end markers */);
    }
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::push_front(const SegmentType &segment) {
    if (m_gopList.empty()) {
        SegmentListType newSegmentList;
        newSegmentList.push_back(segment);
        m_gopList.push_back(newSegmentList);
    } else {
        m_gopList.front().push_front(segment);
    }
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::push_back(const SegmentType &segment) {
    const bool startNewGop = segment.gopBoundary || m_gopList.empty();

    if(startNewGop) {
        SegmentListType newSegmentList;
        newSegmentList.push_back(segment);
        m_gopList.push_back(newSegmentList);
    } else {
        m_gopList.back().push_back(segment);
    }
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::empty() const {
    return m_gopList.empty();
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::clear() {
    m_gopList.clear();
}

template<typename SegmentType>
const SegmentType &GroupedSegmentList<SegmentType>::front() const {
    return m_gopList.front().front();
}

template<typename SegmentType>
SegmentType &GroupedSegmentList<SegmentType>::front() {
    return m_gopList.front().front();
}

template<typename SegmentType>
const SegmentType &GroupedSegmentList<SegmentType>::back() const {
    return m_gopList.back().back();
}

template<typename SegmentType>
SegmentType &GroupedSegmentList<SegmentType>::back() {
    return m_gopList.back().back();
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::insert(iterator beforeThis, const SegmentType &segment) {
    beforeThis.insertBefore(segment);
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::moveAndAppend(GroupedSegmentList &other) {       // Dumb programmer check.
    if (this != &other) {
        GopListType tmpList;
        tmpList.resize(m_gopList.size() + other.m_gopList.size());

        for (size_t count = 0; count < m_gopList.size(); ++count) {
            tmpList[count].swap(m_gopList[count]);
        }

        for (size_t count = 0; count < other.m_gopList.size(); ++count) {
            tmpList[m_gopList.size() + count].swap(other.m_gopList[count]);
        }

        m_gopList.swap(tmpList);
        other.m_gopList.clear();
    }
}

template<typename SegmentType>
porting::list<SegmentType>& GroupedSegmentList<SegmentType>::frontGop() {
    return m_gopList.front();
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::discardGop(const bool keepEndMarkers) {
    bool gopDiscarded = true;

    if (!m_gopList.empty()) {
        if (keepEndMarkers &&
            !m_gopList.front().empty() &&
            (m_gopList.front().back().type == SegmentType::END_OF_CHUNK ||
             m_gopList.front().back().type == SegmentType::END_OF_STREAM)) {
          if (m_gopList.front().size() == 1) {
            gopDiscarded = false;
          } else {
            SegmentListType l;
            l.push_back(m_gopList.front().back());
            m_gopList[0].swap(l);
          }
        } else {
            // Move the front element to the back of the list by swapping each
            // GOP entry.
            for (size_t count = 0; count < m_gopList.size() - 1; ++count) {
                m_gopList[count].swap(m_gopList[count + 1]);
            }
            // Discard the back element.
            m_gopList.pop_back();
        }
    } else {
        LOG_ERROR("Discard GOP called but nothing in GOP list.");
        gopDiscarded = false;
    }

    return gopDiscarded;
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::discardExpiredContent(const iso13818_1::PCR &discardPoint) {
    bool dataWasDiscarded = false;

    // Check to see if we need to discard an expired GOP.
    if (!m_gopList.empty()) {
      iso13818_1::PCR lastPCR = frontGop().back().pcr;

      if (discardPoint > lastPCR) {
        iso13818_1::PCR firstPCR = front().pcr;
        typename SegmentType::LIST::iterator temp = begin();
        while (!firstPCR.isValid()) {
            ++temp;
            firstPCR = temp->pcr;
        }
        typename SegmentType::LIST::iterator i = begin();
        typename SegmentType::LIST::iterator i_end = end();
        ++i.ByGop;
        while (i != i_end && !lastPCR.isValid()) {
            lastPCR = i->pcr;
            ++i;
        }
        if (!lastPCR.isValid()) {
            typename porting::list<SegmentType>::reverse_iterator rTemp = frontGop().rbegin();
            while (!lastPCR.isValid()) {
                ++rTemp;
                lastPCR = temp->pcr;
            }
        }

        LOG_MESSAGE("Discarding a GOP containing " + porting::lexical_cast<porting::string>(lastPCR.toMilliseconds() - firstPCR.toMilliseconds()) + " ms of data");
        dataWasDiscarded = discardGop(true /* Keep end markers */);
        if (!dataWasDiscarded) {
            LOG_MESSAGE("Gop not discarded because it contains only end markers.");
        }
      }
    }

    return dataWasDiscarded;
}

#ifdef WIN32
// C4355: 'this' : used in base member initializer list
#pragma warning(disable: 4355) 
#endif

template<typename SegmentType>
GroupedSegmentList<SegmentType>::iterator::iterator() :
    BySegment(*this),
    ByGop(*this),
    ByChunk(*this),
    m_owner(0),
    m_gopIterator(),
    m_segmentIterator() {
}

template<typename SegmentType>
GroupedSegmentList<SegmentType>::iterator::iterator(
        GroupedSegmentList<SegmentType> &owner,
        typename GroupedSegmentList<SegmentType>::GopListType::iterator gopIterator,
        typename GroupedSegmentList<SegmentType>::SegmentListType::iterator segmentIterator) :
    BySegment(*this),
    ByGop(*this),
    ByChunk(*this),
    m_owner(&owner),
    m_gopIterator(gopIterator),
    m_segmentIterator(segmentIterator) {

}

template<typename SegmentType>
GroupedSegmentList<SegmentType>::iterator::iterator(const iterator &other) :
    BySegment(*this),
    ByGop(*this),
    ByChunk(*this),
    m_owner(other.m_owner),
    m_gopIterator(other.m_gopIterator),
    m_segmentIterator(other.m_segmentIterator) {

}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::iterator::insertBefore(const SegmentType &segment) {
    if (m_owner->m_gopList.empty()) {
        m_owner->push_back(segment);
    } else if (m_gopIterator == m_owner->m_gopList.end()) {
        m_owner->m_gopList.back().insert(m_owner->m_gopList.back().end(), segment);
    } else {
        m_gopIterator->insert(m_segmentIterator, segment);
    }
}

template<typename SegmentType>
GroupedSegmentList<SegmentType>::iterator::TypeTraverseBySegment::TypeTraverseBySegment(iterator &owner) : m_owner(owner){
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator &GroupedSegmentList<SegmentType>::iterator::TypeTraverseBySegment::operator++() {
    // Move to the next segment.
    ++m_owner.m_segmentIterator;

    // If we've reached the end of the current gop, then move to the next gop.
    if (m_owner.m_segmentIterator == m_owner.m_gopIterator->end()) {
        ++m_owner.m_gopIterator;

        // If it's not the last gop in the list, reference the first segment in the new gop.
        if (m_owner.m_gopIterator != m_owner.m_owner->m_gopList.end()) {
            m_owner.m_segmentIterator = m_owner.m_gopIterator->begin();
        }
    }

    return m_owner;
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator &GroupedSegmentList<SegmentType>::iterator::TypeTraverseBySegment::operator--() {
    // If we're at the end of the gop list, we have to step back
    // If we're already at the beginning of the current gop, then move to the previous gop.
    if (m_owner.m_gopIterator == m_owner.m_owner->m_gopList.end() || m_owner.m_segmentIterator == m_owner.m_gopIterator->begin()) {
        --m_owner.m_gopIterator;
        m_owner.m_segmentIterator = m_owner.m_gopIterator->end();
    }

    --m_owner.m_segmentIterator;

    return m_owner;
}

template<typename SegmentType>
GroupedSegmentList<SegmentType>::iterator::TypeTraverseByGop::TypeTraverseByGop(iterator &owner) : m_owner(owner) {
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator &GroupedSegmentList<SegmentType>::iterator::TypeTraverseByGop::operator++() {
    // pre-emptive incase we are on the last gop.
    m_owner.m_segmentIterator = m_owner.m_gopIterator->end();

    ++m_owner.m_gopIterator;

    // If we haven't reached the end of the gop list, then move the segment 
    // iterator to the beginning of the segment list for this gop.
    if (m_owner.m_gopIterator != m_owner.m_owner->m_gopList.end()) {
        m_owner.m_segmentIterator = m_owner.m_gopIterator->begin();
    }

    return m_owner;
}

template<typename SegmentType>
GroupedSegmentList<SegmentType>::iterator::TypeTraverseByChunk::TypeTraverseByChunk(iterator &owner) : m_owner(owner) {
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator &GroupedSegmentList<SegmentType>::iterator::TypeTraverseByChunk::operator++() {
    const Chunk *const currentChunk = m_owner->getChunk();

    while (m_owner.m_gopIterator != m_owner.m_owner->m_gopList.end() && m_owner->getChunk() == currentChunk) {
        ++m_owner.ByGop;
    }

    return m_owner;
}

template<typename SegmentType>
SegmentType &GroupedSegmentList<SegmentType>::iterator::operator*() {
    return *m_segmentIterator;
}

template<typename SegmentType>
const SegmentType &GroupedSegmentList<SegmentType>::iterator::operator*() const {
    return *m_segmentIterator;
}

template<typename SegmentType>
SegmentType *GroupedSegmentList<SegmentType>::iterator::operator->() {
    return &*m_segmentIterator;
}

template<typename SegmentType>
const SegmentType *GroupedSegmentList<SegmentType>::iterator::operator->() const {
    return &*m_segmentIterator;
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::iterator::operator==(const iterator &other) const {
    return
        (m_owner->m_gopList.empty() || other.m_gopIterator == other.m_owner->m_gopList.end()) ?
        m_gopIterator == other.m_gopIterator :
        (m_gopIterator == other.m_gopIterator &&
        m_segmentIterator == other.m_segmentIterator);
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::iterator::operator!=(const iterator &other) const {
    return !(*this == other);
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator &GroupedSegmentList<SegmentType>::iterator::operator++() {
    ++BySegment;
    return *this;
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator &GroupedSegmentList<SegmentType>::iterator::operator--() {
    --BySegment;
    return *this;
}

template<typename SegmentType>
GroupedSegmentList<SegmentType>::reverse_iterator::reverse_iterator(
        GroupedSegmentList<SegmentType> &owner,
        typename GroupedSegmentList<SegmentType>::GopListType::reverse_iterator gopIterator,
        typename GroupedSegmentList<SegmentType>::SegmentListType::reverse_iterator segmentIterator) :
    m_owner(&owner),
    m_gopIterator(gopIterator),
    m_segmentIterator(segmentIterator) {
}

template<typename SegmentType>
SegmentType &GroupedSegmentList<SegmentType>::reverse_iterator::operator*() {
    return *m_segmentIterator;
}

template<typename SegmentType>
const SegmentType &GroupedSegmentList<SegmentType>::reverse_iterator::operator*() const {
    return *m_segmentIterator;
}

template<typename SegmentType>
SegmentType *GroupedSegmentList<SegmentType>::reverse_iterator::operator->() {
    return &*m_segmentIterator;
}

template<typename SegmentType>
const SegmentType *GroupedSegmentList<SegmentType>::reverse_iterator::operator->() const {
    return &*m_segmentIterator;
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::reverse_iterator::operator==(const reverse_iterator &other) const {
    return
        m_gopIterator == other.m_gopIterator &&
        m_segmentIterator == other.m_segmentIterator;
}

template<typename SegmentType>
bool GroupedSegmentList<SegmentType>::reverse_iterator::operator!=(const reverse_iterator &other) const {
    return !(*this == other);
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::reverse_iterator &GroupedSegmentList<SegmentType>::reverse_iterator::operator++() {
    ++m_segmentIterator;
    if (m_segmentIterator == m_gopIterator->rend()) {
        ++m_gopIterator;
        if (m_gopIterator != m_owner->m_gopList.rend()) {
            m_segmentIterator = m_gopIterator->rbegin();
        }
    }
    return *this;
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator::TypeTraverseBySegment &GroupedSegmentList<SegmentType>::iterator::TypeTraverseBySegment::operator=(const TypeTraverseBySegment &) {
    // Do nothing.
    return *this;
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator::TypeTraverseByGop &GroupedSegmentList<SegmentType>::iterator::TypeTraverseByGop::operator=(const TypeTraverseByGop &) {
    // Do nothing.
    return *this;
}

template<typename SegmentType>
typename GroupedSegmentList<SegmentType>::iterator::TypeTraverseByChunk &GroupedSegmentList<SegmentType>::iterator::TypeTraverseByChunk::operator=(const TypeTraverseByChunk &) {
    // Do nothing.
    return *this;
}

template<typename SegmentType>
void GroupedSegmentList<SegmentType>::labelSegment(SegmentType& segment, unsigned int positionFlags) {
    switch (segment.type) {
        case SegmentType::NORMAL:
        case SegmentType::WEBVTT_TIMEREF:
            segment.m_streamInfo |= positionFlags;
            break;
        default:
            LOG_ERROR("Failed to label segment in list as start/end of chunk because it wasn't normal or webvtt timeref.");
    }
}

template<typename SegmentType>
    void GroupedSegmentList<SegmentType>::labelBoundingSegments() {
    if (!GroupedSegmentList<SegmentType>::empty()) {
        labelSegment(GroupedSegmentList<SegmentType>::front(), ABR_STREAM_INFO_AT_START_OF_CHUNK);
        labelSegment(GroupedSegmentList<SegmentType>::back(), ABR_STREAM_INFO_AT_END_OF_CHUNK);
    } else {
        LOG_ERROR("Failed to label segments because the list was empty.");
    }
}

} // namespace abr

#endif

