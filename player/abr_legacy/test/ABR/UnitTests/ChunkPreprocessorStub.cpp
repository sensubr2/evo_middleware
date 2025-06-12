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
 * $Id: ChunkPreprocessorStub.cpp 9514 2014-06-04 14:54:31Z casadoma $
 */

#include "Chunk.h"
#include "ChunkFlushTrigger.h"
#include "AbandonChunk.h"
#include "ChunkPreprocessorStub.h"
#include "SyncContext.h"

namespace abr {
namespace stubs {

ChunkPreprocessorStub::ChunkPreprocessorStub(abr::DelivererCallback &callback, abr::StreamStatistics &statistics, DeliveryMode &deliveryMode) :
    m_callback(callback), m_statistics(statistics),m_deliveryMode(deliveryMode) {
}

void ChunkPreprocessorStub::setChunkSegmenter(abr::ChunkSegmenter &chunkSegmenter) {
}

void ChunkPreprocessorStub::acceptChunk(abr::porting::shared_ptr<abr::Chunk> chunk) {
    using namespace abr;
    
    // Handle a flushing chunk
    if (chunk->isFlushTrigger()) {
        // Retrieve the flushing chunk specifics
        SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
        flushContext.notifyComplete(m_callback);
    }
    if(chunk->getChunkType() == abr::Chunk::ABANDON_CURRENT_SEGMENT) {
        static_cast<abr::AbandonChunk*>(chunk.get())->getFlushContext().notifyComplete();
    }
}

void ChunkPreprocessorStub::setForcePcrSegmentation(const bool force) {
}

void ChunkPreprocessorStub::notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result, const ABR_PREPROCESS_INFO *const preProcessingResultInfo, const unsigned long resultantDataLength) {
}

void ChunkPreprocessorStub::acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData) {}

void ChunkPreprocessorStub::setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface) {}

void ChunkPreprocessorStub::saveNotDownloadedChunk(const porting::string label, const unsigned long segmentNumber) {}

bool ChunkPreprocessorStub::chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber) {
    return false;
}

void ChunkPreprocessorStub::release() {

}

void ChunkPreprocessorStub::setStreamSyncingRequired() {}

} //namespace stubs

} //namespace abr

