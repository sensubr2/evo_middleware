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
 * $Id: ChunkPreprocessorStub.h 9514 2014-06-04 14:54:31Z casadoma $
 */

#ifndef __CHUNK_PREPROCESSOR_STUB_H__
#define __CHUNK_PREPROCESSOR_STUB_H__

#include "ChunkPreprocessor.h"
#include "StreamStatistics.h"
#include "DeliveryMode.h"

namespace abr {
namespace stubs {

class ChunkPreprocessorStub : public abr::BaseChunkPreprocessor {
protected:
    abr::DelivererCallback &m_callback;
    abr::StreamStatistics &m_statistics;
    abr::DeliveryMode &m_deliveryMode;
public:
    ChunkPreprocessorStub(abr::DelivererCallback &callback, abr::StreamStatistics &statistics,abr::DeliveryMode &deliveryMode);
    virtual void setChunkSegmenter(abr::ChunkSegmenter &chunkSegmenter);
    virtual void acceptChunk(abr::porting::shared_ptr<abr::Chunk> chunk);
    virtual void setForcePcrSegmentation(const bool force);
    virtual void notifyPreProcessingComplete(const ABR_PREPROCESS_RESULT result, const ABR_PREPROCESS_INFO *const preProcessingResultInfo, const unsigned long resultantDataLength);
    virtual void acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData);
    virtual void setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface);
    virtual void saveNotDownloadedChunk(const porting::string label, const unsigned long segmentId);
    virtual bool chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber);
    virtual void setStreamSyncingRequired();
    /*
     * release the object that do not belong to it, if any (chunks could be one of this objects)
     * It have to calledbefore the destructor is executed
     *
    */

    virtual void release();
};


} //namespace stubs
} //namespace abr

#endif //__CHUNK_PREPROCESSOR_STUB_H__
