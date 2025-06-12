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
#include "BinaryPointerFileAssetDetail.h"

#include "BpfStructures.h"
#include "SegmentCount.h"
#include "DeliveryClock.h"
#include "SeekRequest.h"

namespace legacy_abr {

BinaryPointerFileAssetDetail::BinaryPointerFileAssetDetail(
    porting::shared_ptr<binary_pointer_file::Type> binaryPointerFile) :
    AssetDetail(false), // set enableVirtualLivePoint to false, as Binary Pointer does not support Virtual Live Point
    m_binaryPointerFile(binaryPointerFile) {
}

DurationMs BinaryPointerFileAssetDetail::getCurrentPosition(const PositionResolutionData &positionResolutionData) const {
    const DurationMs basePositionMs = getSeekPositionForSegmentId(getBasePosition(positionResolutionData));
    const DurationMs currentPositionMs = getSeekPositionForSegmentId(positionResolutionData.getSegmentIdBeingDelivered());
    
    const DurationMs msThroughChunk = (positionResolutionData.getDeliveryClock().getDeliveryTimeAt(positionResolutionData.getCurrentTime()) - positionResolutionData.getFirstPcrInSegment()).toMilliseconds();

    return
        currentPositionMs < basePositionMs ?
        -static_cast<int>(basePositionMs - currentPositionMs) + msThroughChunk:
        currentPositionMs - basePositionMs + msThroughChunk;
}

//ms in stream
DurationMs BinaryPointerFileAssetDetail::getSeekPositionForSegmentId(const unsigned int chunkId) const {
    const unsigned int locationOfChunkInVector = chunkId - m_binaryPointerFile->get<binary_pointer_file::GLOBAL_METADATA>().m_data.get<global_metadata::FIRST_CHUNK_NUMBER>().m_data.m_value;
    return
        locationOfChunkInVector < m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data.size() ?
        static_cast<porting::uint32_t>(
            m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[locationOfChunkInVector].get<chunk_metadata::TIMESTAMP>().m_data.m_value -
            m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[0].get<chunk_metadata::TIMESTAMP>().m_data.m_value) :
        0U;
}

unsigned long BinaryPointerFileAssetDetail::getChunkIdForSeekPositionMs(const DurationMs seekPositionMs) const {
    
    int mid = -1;
    int first = 0, last = m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data.size() - 1;
    bool done = false;
    while (!done && first <= last) {
       mid = (first + last) / 2;
       if (seekPositionMs > static_cast<DurationMs>(m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[mid].get<chunk_metadata::TIMESTAMP>().m_data.m_value)){
           first = mid + 1;
       } else if (seekPositionMs < static_cast<DurationMs>(m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[mid].get<chunk_metadata::TIMESTAMP>().m_data.m_value)) {
           last = mid - 1;
       } else {
         done = true;
       }
   }

    return mid + m_binaryPointerFile->get<binary_pointer_file::GLOBAL_METADATA>().m_data.get<global_metadata::FIRST_CHUNK_NUMBER>().m_data.m_value;
}

DurationMs BinaryPointerFileAssetDetail::getAssetDurationMs() const {

    return m_binaryPointerFile->get<binary_pointer_file::GLOBAL_METADATA>().m_data.get<global_metadata::DURATION>().m_data.m_value;
}

DurationMs BinaryPointerFileAssetDetail::getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const {
    const unsigned int locationOfChunkInVector = mediaSequenceNo - m_binaryPointerFile->get<binary_pointer_file::GLOBAL_METADATA>().m_data.get<global_metadata::FIRST_CHUNK_NUMBER>().m_data.m_value;
    DurationMs chunkDuration = 0;
    /* If the chunkId does not refer to the last chunk, work out the duration by comparing
        the first timestamp in chunk n with the first timestamp in chunk n+1. */
    if (m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data.size() > locationOfChunkInVector + 1) {
        chunkDuration = m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[locationOfChunkInVector+1].get<chunk_metadata::TIMESTAMP>().m_data.m_value
                        - m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[locationOfChunkInVector].get<chunk_metadata::TIMESTAMP>().m_data.m_value;
    } else {
        /* Otherwise, use the last chunks timestamp, and the total asset duration. */
        DurationMs assetDuration = m_binaryPointerFile->get<binary_pointer_file::GLOBAL_METADATA>().m_data.get<global_metadata::DURATION>().m_data.m_value;
        chunkDuration = m_binaryPointerFile->get<binary_pointer_file::CHUNK_METADATA>().m_data[locationOfChunkInVector].get<chunk_metadata::TIMESTAMP>().m_data.m_value;
        chunkDuration = assetDuration - chunkDuration;
    }
    return chunkDuration;
}

SeekResponse BinaryPointerFileAssetDetail::getSeekPosition(const SeekRequest &seekRequest) const {
    
    class SeekPositionVisitor: public SeekRequest::SeekPositionVisitor{
    public:
        SeekPositionVisitor(const BinaryPointerFileAssetDetail& assetTimeResolver,const SeekRequest &seekRequest_):
            self(assetTimeResolver),m_seekRequest(seekRequest_){}
        void visit(SeekRequest::TimeLineMsSeekPosition& position) {

            unsigned long seekDestinationMs = self.getBasePosition(m_seekRequest);

            DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping = DEPRECATED_ABR_SEEK_NOT_CLIPPED;

            // See if we're trying to seek before the start of the asset (0ms).
            if (position.m_seekPosition < 0 && static_cast<unsigned long>(position.m_seekPosition * -1) > seekDestinationMs) {
               // Clip at the beginning of the asset.
               seekDestinationMs = 0;
               boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_START;
            } else {
                // Else the seek to position will be the sum of the relative point and the requested position offset.
                seekDestinationMs += position.m_seekPosition;
                // Check for attempts to seek beyond the end of the VOD asset.
                if (static_cast<DurationMs>(seekDestinationMs) > self.getAssetDurationMs()) {
                    // Clip at the end of the asset.
                    boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_END;
                    seekDestinationMs = self.getAssetDurationMs();
                }
            }

            const unsigned long segmentIdForSeekPosMs = self.getChunkIdForSeekPositionMs(seekDestinationMs);
            const unsigned long seekPositionForChunkId = self.getSeekPositionForSegmentId(segmentIdForSeekPosMs);

            m_response = SeekResponse(
                // The attained position is the millisecond offset of the start of the seek chunk.
                seekPositionForChunkId,
                // Clipped if we tried to seek outside of the asset.
                boundaryClipping,
                // Where we sought to.
                segmentIdForSeekPosMs,
                // And finally, if we think this is the virtual live point.
                true
                );

        }


        void visit(SeekRequest::UtcInstantSeekPosition& position) {
            LOG_ERROR("UTC based seek is not implemented for BinaryPointerFileAssetDetail, returning empty SeekResponse");
        }
        const BinaryPointerFileAssetDetail& self;
        const SeekRequest &m_seekRequest;
        SeekResponse m_response;
    };

    SeekPositionVisitor seekVisitor(*this,seekRequest);
    seekRequest.getSeekPosition().accept(seekVisitor);
    return seekVisitor.m_response;


}

DurationMs BinaryPointerFileAssetDetail::getBasePosition(const PositionResolutionData &positionResolutionData) const {
    DurationMs basePosition = 0;

    switch (positionResolutionData.getPositionMode()) {

        case DEPRECATED_ABR_POSITION_START_POINT:
        case DEPRECATED_ABR_POSITION_REVIEW_BUFFER_START:
        case DEPRECATED_ABR_POSITION_RESTART:
            basePosition = 0;
            break;

        case DEPRECATED_ABR_POSITION_END_POINT:
            basePosition = getAssetDurationMs();
            break;

        case DEPRECATED_ABR_POSITION_RELATIVE:
            // At the moment this is coarse, because we seek only relative to the chunk boundary.
            basePosition = getSeekPositionForSegmentId(positionResolutionData.getSegmentIdBeingDelivered());
            break;

        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    return basePosition;
}

DEPRECATED_ABR_ASSET_TYPE BinaryPointerFileAssetDetail::getAssetType() const {
    return DEPRECATED_ABR_ASSET_TYPE_VOD;
}

AssetTimeline::TimelineReferencePoint BinaryPointerFileAssetDetail::getReferencePoint() const {
    return AssetTimeline::TimelineReferencePoint();
}

void BinaryPointerFileAssetDetail::restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint) {
    // Do nothing.
}

} // namespace legacy_abr
