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
#ifndef CHUNKINLINE_H
#define CHUNKINLINE_H

#include "Chunk.h"
#include "Segment.h"

namespace legacy_abr {

template<typename GroupedSegmentListType>
porting::shared_ptr<GroupedSegmentListBase> Chunk::releaseSegmentsList(porting::shared_ptr<Chunk> thisChunkPtr, porting::shared_ptr<Chunk> previousChunkPtr) {
    porting::shared_ptr<GroupedSegmentListBase> anonymousSegmentListPtr = m_segments;
    // Release the reference to the segments from the chunk.
    m_segments.reset();

    if (anonymousSegmentListPtr.get()) {
        GroupedSegmentListType &typedSegmentList = *static_cast<GroupedSegmentListType*>(anonymousSegmentListPtr.get());

        for (typename GroupedSegmentListType::iterator i = typedSegmentList.begin(); i != typedSegmentList.end(); ++i) {
            // Only set a chunk dependancy if not null, as the deliverer requires all entries to be valid.
            if(thisChunkPtr.get()) {
                i->setChunk(thisChunkPtr);
            }
            if(i->needPreviousChunk()) {
                if (previousChunkPtr.get()) {
                    // A bit messy, but we only want to reference the previous chunk if it is signalling the end of the previous chunk.
                    if(i->type == deliverer::paced::Segment::END_OF_CHUNK) {
                        i->clearChunkDependencies();
                    }
                    i->setChunk(previousChunkPtr);
                } else {
                    LOG_ERROR("needed previous chunk, but it has been released, SERIOUS BUG.");
                }
            }
        }
    }

    // Associate the chunk with the segment.s
    return anonymousSegmentListPtr;
}

template<typename GroupedSegmentListType>
void Chunk::associateSegmentList(porting::shared_ptr<GroupedSegmentListBase> segmentList) {
    m_segments = segmentList;
    GroupedSegmentListType &segListRef = *static_cast<GroupedSegmentListType*>(segmentList.get());
    typename GroupedSegmentListType::const_iterator
      segListRefEnd = segListRef.end();
    for (typename GroupedSegmentListType::const_iterator i = segListRef.begin();  i != segListRefEnd && !m_referencePcr.isValid() ; ++i) {
        if (i->pcr.isValid()) {
            m_referencePcr = i->pcr;
        }
    }
}

template<typename GroupedSegmentListType>
void Chunk::getSegmentsPCRInMilliseconds(porting::vector<DurationMs> &vector) {
    if (m_segments.get()) {
      GroupedSegmentListType &segments = *static_cast<GroupedSegmentListType*>(m_segments.get());

      for(typename GroupedSegmentListType::iterator iter = segments.begin(); iter!=segments.end(); ++iter) {
        if (iter->pcr.isValid()){
            DurationMs d = iter->pcr.toMilliseconds();
            vector.insert(vector.begin(),d);
        }
      }
    }
}

} // namespace abr

#endif

