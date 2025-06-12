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
 * $Id: TrivialPreprocessor.h 9637 2014-06-17 15:29:44Z casadoma $
 */

#ifndef __TRIVIAL_PREPROCESSOR_H__
#define __TRIVIAL_PREPROCESSOR_H__

#include "ChunkPreprocessorStub.h"
#include "DownloadFromExpectations.h"
#include "DeliveryModeChangeListener.h"

namespace abr {
namespace mocks {

class TrivialPreprocessor : public abr::stubs::ChunkPreprocessorStub {
public:
    TrivialPreprocessor(abr::DelivererCallback &callback, abr::StreamStatistics &statistics,abr::DeliveryMode &deliveryMode);
    virtual void acceptChunk(abr::porting::shared_ptr<abr::Chunk> chunk);
    /**
     * Check on whether all expectations have been exhausted.
     */
    int remainingExpectationCount() const;
    /**
     * Blocks calling thread until expectations exhausted.
     */
    void waitForAllSegmentsToBeAccepted();
    /**
     * Link this object to the expectations so that they can be checked off.
     */
    void setSegments(abr::mocks::DownloadFromExpectations *d);
    /// @returns true when all expectations have been processed
    bool allConsumed() const;
    /// @returns number of MISSING chunks that have been seen
    int missingChunks() const;
	/// @returns whether the buffer was flushed after playback began.
    bool wasBufferFlushedDuringPlayback() const;
    virtual void acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData) ;
    virtual void setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface);

    virtual void saveNotDownloadedChunk(const porting::string label, const unsigned long segmentId);

    virtual bool chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber);

    virtual void setStreamSyncingRequired();

    void setSelectedExtMediaName(const porting::string& extMediaName);

    abr::BaseSystemCounter& getSystemCounter();
    virtual void release();

private:
    bool  processDataPiece(abr::porting::list<abr::mocks::ExpectationDetail::Pieces> * pieces, abr::porting::shared_ptr<abr::Chunk> chunk);

    abr::mocks::BLOBS m_segments;
    abr::porting::condition m_condition;
    mutable abr::porting::mutex m_mutex;
    abr::mocks::DownloadFromExpectations *m_downloadExpectations;
    bool m_hadError;
    int m_missingChunkCount;
    bool m_contentReceived;
    bool m_contentFlushed;
    abr::porting::vector<abr::porting::shared_ptr<abr::Chunk> > m_storedSegments;
    abr::porting::shared_ptr<DeliveryModeChangeListener> m_deliveryModeChangeListener;

  // container for the streams from the master playlist. Populated from the receiver
    porting::vector<ExtMediaStreamData> m_extMediaData;

    // Interface to pass desired streams back to the receiver class.
    ISelectedStreamPublishingInterface* m_receiverInterface;

    Primitive<bool,false> m_isExtMediaSelected;
    porting::vector<porting::string> m_extMediaToSelect;

};

} //namespace mocks
} //namespace abr

#endif //__TRIVIAL_PREPROCESSOR_H__
