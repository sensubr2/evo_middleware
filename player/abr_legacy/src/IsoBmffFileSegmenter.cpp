/*
 * Copyright (c) 2013: NDS Limited 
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

#include "IsoBmffFileSegmenter.h"
#include "IsoBmffSegmentParser.h"
#include "Chunk.h"
#include "DownloadableSegment.h"
#include "IsoBmffFileChunk.h"

namespace legacy_abr {

namespace deliverer {
        
namespace paced {


IsoBmffFileSegmenter::IsoBmffFileSegmenter(legacy_iso13818_1::PCR delayStart) :
    m_segmenter(delayStart), m_progressForFakePacing(0) {
}

bool IsoBmffFileSegmenter::ingestSegments(porting::shared_ptr<Chunk> chunk,
                                          porting::shared_ptr<Chunk> previousChunk,
                                          IsoBmffFileChunk::LIST &outputSegments)
{
    porting::shared_ptr<GroupedSegmentListBase> chunkSegments =
        chunk->releaseSegmentsList<IsoBmffFileChunk::LIST>(chunk, previousChunk);
    IsoBmffFileChunk::LIST &segments =
        *static_cast<IsoBmffFileChunk::LIST*>(chunkSegments.get());
    outputSegments.moveAndAppend(segments);

    return (!outputSegments.empty() &&
            (outputSegments.back().type == Segment::END_OF_STREAM));
}


void IsoBmffFileSegmenter::generateSegments(Chunk &chunk)
{
    /* Create a new anonymous segment list, then associate that list with the
     *  chunks that are associated with the complete IsoBmff file.  There are
     *  two nominal cases:
     *  1: one initSeg chunk and one body chunk (complete)
     *  2: one initSeg chunk, one body chunk (up to wrap), one body chunk (past
     *      wrap)
     */
    porting::shared_ptr<GroupedSegmentListBase>
                              anonymousSegmentList(new IsoBmffFileChunk::LIST);
    IsoBmffFileChunk::LIST &segments =
        *static_cast<IsoBmffFileChunk::LIST*>(anonymousSegmentList.get());

    /* ChunkPreprocessor() includes a path that will pass MISSING chunks through
     *  generateSegments().  This causes this code to blow up ... which is bad.
     */
    if (chunk.isSegmentAvailable()) {
        /*
         * If this is the first segment than we've got to initialize the
         *  fakePacing variable.
         */
        if(chunk.isFirstSegment()) {
            m_progressForFakePacing = legacy_iso13818_1::PCR(0);
        }

        uint8_t  *blockData;
        uint64_t  blockDataLen;
        IsoBmffSegmentParser *isoBmffParser =
            (IsoBmffSegmentParser *)(chunk.getSegmentParser().get());

        /*
         * Extract the contiguous blocks of data from the parser and link these
         *  together in the anonymous segment list.  At delivery time, these
         *  will be re-assembled into a contiguous file and stored locally to
         *  disk by the client API.
         */
        int idx = 0;
        bool newGop = true;
        while (isoBmffParser->getBuffer(blockData, blockDataLen, idx)) {
            segments.push_back(IsoBmffFileChunk(blockData,
                                                blockDataLen,
                                                m_progressForFakePacing,
                                                newGop));
            ++idx;
            newGop = false;
        }

        /* Adjust the fakePacing variable to account for the current IsoBmff
         *  file
         */
        DurationMs accurateChunkDuration =
            static_cast<DurationMs>(isoBmffParser->parsedData().getFragmentDuration());

        chunk.getDownloadableSegment()->setSegmentDurationMs(accurateChunkDuration, DownloadableSegment::ObservedDuration);

        m_progressForFakePacing += legacy_iso13818_1::PCR().fromMilliseconds(accurateChunkDuration);

        /*
         * The anonymous segment list needs to be bracketed by control segments.
         *  This action cannot be performed earlier as
         *  anonymousSegmentList->front() doesn't contain anything until the
         *  data-segments have been added to this list.
         */

        /* Step-1 ... add a book-end START_OF_CHUNK segment to the front */
        segments.push_front(IsoBmffFileChunk(Segment::START_OF_CHUNK, segments.front()));

        /* Step-2 ... add a RETUNE segment if this is the first-time-through */
        if(chunk.isFirstSegment()) {
            IsoBmffFileChunk tuningSegment(Segment::STREAM_RETUNE, segments.front());
            tuningSegment.pcr.invalidate();
            segments.push_front(tuningSegment);
        }

        /* Step-3 ... add a book-end END_OF_<thing> segment to the front */
        if (!chunk.isLastSegment()) {
            segments.push_back(IsoBmffFileChunk(Segment::END_OF_CHUNK, segments.back()));
        } else {
            segments.push_back(IsoBmffFileChunk(Segment::END_OF_STREAM, segments.back()));
        }
    }

    /* Final step ... copy our local segment list to the chunk's m_segments */
    chunk.associateSegmentList<IsoBmffFileChunk::LIST>(anonymousSegmentList);
}


} // namespace paced

} // namespace deliverer

} // namespace legacy_abr
