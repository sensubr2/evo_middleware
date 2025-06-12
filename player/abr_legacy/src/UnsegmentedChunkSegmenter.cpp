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
#include "UnsegmentedChunkSegmenter.h"

#include "Chunk.h"
#include "DownloadableSegment.h"
#include "UnsegmentedChunk.h"

namespace legacy_abr {

namespace deliverer {
        
namespace paced {

UnsegmentedChunkSegmenter::UnsegmentedChunkSegmenter(legacy_iso13818_1::PCR delayStart) : m_segmenter(delayStart)
    , m_progressForFakePacing(0) {
}

bool UnsegmentedChunkSegmenter::ingestSegments(porting::shared_ptr<Chunk> chunk, porting::shared_ptr<Chunk> previousChunk, UnsegmentedChunk::LIST &outputSegments) {
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments = chunk->releaseSegmentsList<UnsegmentedChunk::LIST>(chunk, previousChunk);
    if (chunkSegments.get()) {
        UnsegmentedChunk::LIST &segments = *static_cast<UnsegmentedChunk::LIST*>(chunkSegments.get());
        outputSegments.moveAndAppend(segments);
    }

    return !outputSegments.empty() && outputSegments.back().type == Segment::END_OF_STREAM;
}

void UnsegmentedChunkSegmenter::generateSegments(Chunk &chunk) {

    if(chunk.isFirstSegment()) {
        m_progressForFakePacing = legacy_iso13818_1::PCR(0);
    }

    // If the parent segment is split on a circular buffer wrap point then we need to know for sync & go
    // (2 calls will need to be made to persistFullSegment)
    bool isWrapped = chunk.segmentWrapsCircularBuffer();
    
    porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new UnsegmentedChunk::LIST);
    UnsegmentedChunk::LIST &segments = *static_cast<UnsegmentedChunk::LIST*>(anonymousTypedSegmentList.get());
    UnsegmentedChunk primaryBuffer(
        TsSegment(
            reinterpret_cast<unsigned char *const>(chunk.getSegmentBuffer()->p_buff), 
            chunk.getSegmentBuffer()->buff_length, 
            TsSegment::Timestamp(false, m_progressForFakePacing), 
            true),
        isWrapped    
        );
    segments.push_back(primaryBuffer);

    if (isWrapped) {
        LOG_WARNING("Circular buffer wrap point encountered whilst downloading asset.  Segment " + chunk.getSegmentPath() + " will be split into two.");
        segments.push_back(
            UnsegmentedChunk(
                TsSegment(
                    reinterpret_cast<unsigned char *const>(chunk.getSegmentBuffer()->p_buff_aux), 
                    chunk.getSegmentBuffer()->buff_aux_length, 
                    TsSegment::Timestamp(false, m_progressForFakePacing), 
                    false),
                false
                ));
    }

    const TsSegment startOfChunk(Segment::START_OF_CHUNK, segments.front());
    segments.push_front(UnsegmentedChunk(startOfChunk, false));

    // Attempt to work out an accurate chunk duration by examining the indexes...
    DurationMs estimatedChunkDuration = 0;
    DownloadableSegment::DurationAccuracy accuracy = chunk.getDownloadableSegment()->getSegmentDurationMs(estimatedChunkDuration);
    DurationMs accurateChunkDuration = 0;

    if(accuracy < DownloadableSegment::PrescribedDuration) {
        bool done = false;
        legacy_abr::porting::vector<IndexData::Index> indexes;
        chunk.getIndexData(indexes);

        for (legacy_abr::porting::vector<IndexData::Index>::const_iterator iter = indexes.begin();
            iter != indexes.end() && !done;
            ++iter) {
        
            // Catch headend bug which creates wild index durations
            const unsigned int wildIndexMultiple = 4;
            if (iter->m_fields.get<IndexData::Index::INDEX_DURATION>().m_data.m_value > (estimatedChunkDuration * wildIndexMultiple)) {
                if (accurateChunkDuration < estimatedChunkDuration) {
                    accurateChunkDuration = estimatedChunkDuration;
                }
                done = true;
            } else {
                // Otherwise increase the accurate duration by the index duration
                accurateChunkDuration += iter->m_fields.get<IndexData::Index::INDEX_DURATION>().m_data.m_value;
            }
        }
    } else {
        accurateChunkDuration = estimatedChunkDuration;
    }
    
    // Increase our current progress
    m_progressForFakePacing += legacy_iso13818_1::PCR().fromMilliseconds(accurateChunkDuration);
    
    const TsSegment endOfChunk(
            !chunk.isLastSegment() ? Segment::END_OF_CHUNK : Segment::END_OF_STREAM,
            segments.back());
    segments.push_back(UnsegmentedChunk(endOfChunk, false));

    if(chunk.isFirstSegment()) {
        TsSegment tuningSegment(Segment::STREAM_RETUNE, segments.front());
        tuningSegment.pcr.invalidate();
        segments.push_front(UnsegmentedChunk(tuningSegment, false));
    }

    chunk.associateSegmentList<UnsegmentedChunk::LIST>(anonymousTypedSegmentList);
}

} // namespace paced

} // namespace deliverer

} // namespace legacy_abr
