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
 * $Id: TrivialPreprocessor.cpp 9814 2014-07-02 13:12:33Z casadoma $
 */

#include "AbrCommon.h"
#include "gtest/gtest.h"
#include "TestHelper.h"
#include "TrivialPreprocessor.h"
#include "ChunkFlushTrigger.h"
#include "AbandonChunk.h"

namespace abr {
namespace mocks {

TrivialPreprocessor::TrivialPreprocessor(abr::DelivererCallback &callback, abr::StreamStatistics &statistics, DeliveryMode &deliveryMode) :
    ChunkPreprocessorStub(callback, statistics,deliveryMode),
    m_segments(), 
    m_downloadExpectations(0), 
    m_hadError(false),
	m_missingChunkCount(0),
    m_contentReceived(false),
    m_contentFlushed(false) {
    struct TrivialPreprocesorDeliveryModeChangeListener: public DeliveryModeChangeListener {
        TrivialPreprocesorDeliveryModeChangeListener(TrivialPreprocessor& preprocesor):
            self(preprocesor){
        }
        bool handleDeliveryModeChanged(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode){
            if (newDeliveryMode == ABR_DELIVERY_MODE_DELIVERING) {
                self.m_storedSegments.clear();
            }
            return true;
        }
        void waitForDeliveryModeChangeCompletion() {

        }
        TrivialPreprocessor& self;
    };
    m_deliveryModeChangeListener.reset(static_cast<DeliveryModeChangeListener*>( new TrivialPreprocesorDeliveryModeChangeListener(*this)));
    m_deliveryMode.addListener(*m_deliveryModeChangeListener);

}


void TrivialPreprocessor::release() {
    ChunkPreprocessorStub::release();
    m_storedSegments.clear();
}

bool TrivialPreprocessor::processDataPiece(abr::porting::list<abr::mocks::ExpectationDetail::Pieces> * pieces, abr::porting::shared_ptr<abr::Chunk> chunk) {
    bool wasNotified = false;
    pieces->pop_front();
    if(pieces->empty()) {
        if (chunk->getChunkType() != abr::Chunk::MISSING_VIDEO) {
            EXPECT_EQ(abr::Chunk::SEGMENT_VIDEO_END, chunk->getChunkType());
        }
        m_contentReceived = true;
        m_segments.pop_front();
        //If we're out of segments, notify
        if(m_segments.empty()) {
            m_condition.notify_one();
            wasNotified = true;
            //Otherwise, kick the expectation's clock just in case it needs it!
        } else if(m_downloadExpectations) {
            m_downloadExpectations->simulateDeliverer(chunk->getDownloadableSegment()->getAmountAlreadyInBuffer());
            if (m_deliveryMode == ABR_DELIVERY_MODE_DELIVERING) {
                m_statistics.setCurrentSegmentId(chunk->getSegmentId());
            } else {
                // store the chunk, so we simulated th the buffer receiver can run out of free segments
                // until the delivery mode change again.
                m_storedSegments.push_back(chunk);
            }
            int count = 0;
            do {
                count = m_downloadExpectations->kickClock();
                EXPECT_LE(static_cast<size_t>(count), m_segments.size());
                if(count > 0) {
                    m_statistics.exposeStats(&m_callback);
                    m_segments.pop_front();
                    //Check if we're out of segments again ...
                    if(m_segments.empty()) {
                        m_condition.notify_one();
                        wasNotified = true;
                    }
                } 
            } while (count > 0);
        }
    } else if(m_downloadExpectations) {
        m_downloadExpectations->simulateDeliverer(0);
        m_statistics.exposeStats(&m_callback);
    }

    return wasNotified;
}

void TrivialPreprocessor::acceptChunk(abr::porting::shared_ptr<abr::Chunk> chunk) {
    bool needTowait = false;
    if(chunk->getChunkType() == Chunk::ABANDON_CURRENT_SEGMENT) {
        LOG_MESSAGE("Abandoning chunk");
        static_cast<abr::AbandonChunk*>(chunk.get())->getFlushContext().notifyComplete();
    } else if(chunk->isSendInfoType()) {
        LOG_MESSAGE("SendInfo chunk");
    }
    else {
        if(chunk->getChunkType() == Chunk::DOWNLOAD_INITIALISER) {
            LOG_MESSAGE("Download Initializer chunk");
            m_downloadExpectations->kickClock();
        }
        if (m_isExtMediaSelected && chunk->isSegmentDownloaded())
        {
            // this should be called from a different context, but we are in a test only so it should work.
            m_receiverInterface->passSelectedStreams(m_extMediaData);
            m_isExtMediaSelected = false;
        }
        abr::porting::mutex::scoped_lock lock(m_mutex);
        //Call the base class to ensure that flush chunks are notified.
        ChunkPreprocessorStub::acceptChunk(chunk);
        if (chunk->getChunkType()== abr::Chunk::SEGMENT_VIDEO_START) {
            ASSERT_EQ(0U,chunk->m_bufferOffset);
        }
        if(chunk->isSegmentAvailable()) {
            m_receiverInterface->deliveredPTS(chunk->getDownloadableSegment()->getLabelledBitrate(), chunk->getFirstPts());
        }

        //Pop any local expectations that aren't segments
        while(!m_segments.empty() && m_segments.front().m_type != Segment) {
            m_segments.pop_front();
        }

        if(chunk->getChunkType() == Chunk::MISSING_VIDEO) {
            ++m_missingChunkCount;

            // no tests have a MISSING segment that is also the first segment
            EXPECT_FALSE(chunk->isFirstSegment()) << "MISSING segment is not expected to be first segment";

            if (!m_segments.empty()) {
                ExpectationDetail& d = m_segments.front();
                EXPECT_FALSE(d.m_dataPieces.empty()) << "there should always be data in a segment";
                if(!d.m_dataPieces.empty()) {
                    ExpectationDetail::Pieces &piece = d.m_dataPieces.front();
                    // Check that we were expecting to get a missing chunk.
                    EXPECT_TRUE(piece.m_isMissing) << "Segment " << chunk->getSegmentPath().c_str() << " not expected to be missing";
                    if (piece.m_isMissing) {
                        LOG_MESSAGE("Missing " + chunk->getSegmentPath());
                        needTowait = processDataPiece(&d.m_dataPieces, chunk);
                    }
                }
            }
        }

        if (!chunk->isFlushTrigger() && !m_segments.empty()) {
            ABR_CIRCULAR_BUFFER_ENTRY entry = chunk->getChunkBuffer();
            if(entry.buff_length > 0) {
                ExpectationDetail& d = m_segments.front();
                EXPECT_FALSE(d.m_dataPieces.empty()) << "there should always be data in a segment";
                if(!d.m_dataPieces.empty()) {
                    ExpectationDetail::Pieces &piece = d.m_dataPieces.front();
                    //Check that the segment specified in expectations has been injected here.
                    const bool sameSegment = (piece.m_isMissing ||
                                             (piece.m_data.get() &&
                                             (entry.buff_length <= piece.m_data->size()) &&
                                             (0 == ::memcmp(entry.p_buff, &(*piece.m_data)[0], entry.buff_length))));
                    EXPECT_TRUE(sameSegment);
                    if(sameSegment) {
                        LOG_MESSAGE("Accepted " + chunk->getSegmentPath());
                        needTowait = processDataPiece(&d.m_dataPieces, chunk);
                    } else {
                        m_hadError = true;
                    }
                }
            }
        } else if(chunk->isFlushTrigger() && m_downloadExpectations) {
            m_downloadExpectations->resetBufferDuration();
            m_statistics.exposeStats(&m_callback);
            if (m_contentReceived) {
                m_contentFlushed = true;
            }
        }
    }
    if(needTowait) {
        m_downloadExpectations->waitForshutdownCalled();
    }
}

int TrivialPreprocessor::remainingExpectationCount() const {
    return m_hadError || m_downloadExpectations->hadError() ? -1 : static_cast<int>(m_segments.size());
}

void TrivialPreprocessor::waitForAllSegmentsToBeAccepted() {
    using namespace abr::test;
    abr::porting::mutex::scoped_lock lock(m_mutex);
    chattyWait(abr::porting::milliseconds(2000), m_condition, lock, bind(&TrivialPreprocessor::remainingExpectationCount, this));
    if(m_downloadExpectations) {
        m_downloadExpectations->simulateDeliverer(0);
        m_statistics.exposeStats(&m_callback);
    }
}

const abr::porting::string paramToStr(ExpectationType type, const ExpectationDetail& e) {
    abr::porting::string s("nonsense");
    switch(type) {
    case Segment:
        s = "Segment";
        if (e.m_byteRange.isValid()) {
            s += porting::string(" Range (len:")+ porting::lexical_cast<porting::string>(e.m_byteRange.getLength())+
                    ", offset:" + porting::lexical_cast<porting::string>(e.m_byteRange.getOffset()) +" )";
        }
        break;
    case Playlist:
        s = "Playlist";
        break;
    case TextSegment:
        s = "TextSegment";
        break;
    case Accept:
        s = "Kicking the clock";
        break;
    case DelivererStart:
        s = "Bursting data in simulated deliverer";
        break;
    case SetUrl:
        s = "Changing the asset";
        break;
    case DownloadError:
        s = "Download Error";
        break;
    case SeekToUtc:
        s = "SeekToUtc";
        break;
    case SeekTo:
        s = "SeekTo";
        break;
    case PreExpectationCheckerFunctor:
        s = "PreExpectationCheckerFunctor to be called";
        break;
    case CheckerFunctor:
        s = "CheckerFunctor to be called";
        break;
    case ChangeDeliveryMode:
        s = "Set Delivery Mode";
        break;
    case DownloadInitialiser:
        s = "DownloadInitialiser Chunk";
        break;
    }
    return s;
}


void TrivialPreprocessor::setSegments(abr::mocks::DownloadFromExpectations *d) {
    //COPY the segments (download will pop before acceptance)
    m_segments = d->getSegments();
    for(abr::mocks::BLOBS::iterator n=m_segments.begin();n!=m_segments.end();++n) {
        LOG_MESSAGE(paramToStr(n->m_type,*n) + " to be requested from " + n->m_url + " is made up of:");
        for(abr::porting::list<abr::mocks::ExpectationDetail::Pieces>::iterator i = n->m_dataPieces.begin();i!=n->m_dataPieces.end();++i) {
            LOG_MESSAGE(
                abr::porting::lexical_cast<abr::porting::string>(i->m_data->size()) + 
                " bytes (" +
                abr::porting::lexical_cast<abr::porting::string>(i->m_contentDuration) +
                "ms of data) that will be delivered @ time " + 
                abr::porting::lexical_cast<abr::porting::string>(i->m_timeOfArrival));
        }
    }
    m_downloadExpectations = d;
}

bool TrivialPreprocessor::allConsumed() const {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    return m_segments.empty();
}

int TrivialPreprocessor::missingChunks() const {
    return m_missingChunkCount;
}

bool TrivialPreprocessor::wasBufferFlushedDuringPlayback() const {
    return m_contentFlushed;
}

void TrivialPreprocessor::setSelectedStreamPublisher(ISelectedStreamPublishingInterface* receiverInterface) {
    m_receiverInterface = receiverInterface;
}

void TrivialPreprocessor::setSelectedExtMediaName(const porting::string& name) {
    m_extMediaToSelect.push_back(name);
}

abr::BaseSystemCounter& TrivialPreprocessor::getSystemCounter() {
    return *m_downloadExpectations;
}

void TrivialPreprocessor::acceptStreamDetails(const porting::vector<ExtMediaStreamData>& extMediaData) {

    m_isExtMediaSelected = false;
    if (!extMediaData.empty()) {
        m_extMediaData = extMediaData;
        // select nothing
        porting::vector<ExtMediaStreamData>::iterator iter;
        for (iter = m_extMediaData.begin() ; iter != m_extMediaData.end() ; iter++) {
            iter->setSelected(false);
        }
        if(m_extMediaToSelect.empty()) {
            // select all
            for (iter = m_extMediaData.begin() ; iter != m_extMediaData.end() ; iter++) {
                iter->setSelected(true);
            }
        } else {
            // select specific stream
            porting::vector<porting::string>::const_iterator extMediaIter;
            for (iter = m_extMediaData.begin() ; iter != m_extMediaData.end() ; iter++) {
                for (extMediaIter = m_extMediaToSelect.begin() ; extMediaIter != m_extMediaToSelect.end() ; extMediaIter++) {
                    if((*extMediaIter) == iter->getName()) {
                        iter->setSelected(true);
                    }
                }
            }
        }
        m_isExtMediaSelected = true;

    }
}

void TrivialPreprocessor::saveNotDownloadedChunk(const porting::string label, const unsigned long segmentNumber) {}

bool TrivialPreprocessor::chunkFailedToDownload(const porting::string label, const unsigned long segmentNumber) {
    return false;
}

void TrivialPreprocessor::setStreamSyncingRequired() {}
} //namespace mocks
} //namespace abr
