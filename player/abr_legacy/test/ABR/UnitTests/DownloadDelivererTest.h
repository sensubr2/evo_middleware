/*
* Copyright (c) 2014: Cisco Systems Limited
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
#ifndef DOWNLOADDELIVERERTEST_H
#define DOWNLOADDELIVERERTEST_H


#include "BufferReceiverTest.h"
#include "DownloadReceiver.h"
#include "DownloadDelivererRole.h"
#include "UnsegmentedChunk.h"
#include "UnsegmentedChunkSegmenter.h"

namespace abr {

namespace network_tests {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT


struct DeliveryTestsCallbacksHandler : virtual public abr::test::BufferReceiverCallbackHandler{
     virtual int checkUrlProximity(const char *url, int *localThreshold) {
        // Set the local threshold as zero
        *localThreshold = 0;
        //Initialise the return value to local
        int result = 0;
        //If it starts with http it's remote
        std::string strURL(url);
        if (strURL.substr(0, 4) == "http") {
            result = 1;
        }
        return result;
    }
    virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
        return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
    }
    virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo,
                                                                ABR_DOWNLOAD_PROGRESS *downloadProgress) {
        return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
    }
};


/**
 * Allow the test to observe PersistFullManifest.
 */
class IPersistFullManifestObserver {
public:
    virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) = 0;
    virtual ~IPersistFullManifestObserver(){}
};
/* @brief The ObservablePersistFullManifestCallbackHandler struct
 * Substitutes the default callbackhandler and notifies the observer
 * when PersistFullManifest callback is done.
 */
struct ObservablePersistFullManifestCallbackHandler : public virtual DeliveryTestsCallbacksHandler {
    ObservablePersistFullManifestCallbackHandler(IPersistFullManifestObserver* observer = NULL) :
        m_PersistFullManifestObserver(observer) {
    }
   virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
        if (NULL != m_PersistFullManifestObserver.get()) {
            m_PersistFullManifestObserver->persistFullManifest(data, length, manifestUrl);
        }
        return DeliveryTestsCallbacksHandler::persistFullManifest(data, length, manifestUrl);
    }
    porting::auto_ptr<IPersistFullManifestObserver> m_PersistFullManifestObserver;
};


/**
 * Allow the test to observe PersistFullSegment.
 */
class IPersistFullSegmentObserver {
public:
    virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                 const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo,
                                                                 ABR_DOWNLOAD_PROGRESS *downloadProgress) = 0;
    virtual ~IPersistFullSegmentObserver(){}
};
/* @brief The ObservablePersistFullManifestCallbackHandler struct
 * Substitutes the default callbackhandler and notifies the observer
 * when PersistFullManifest callback is done.
 */
struct ObservablePersistFullSegmentCallbackHandler : public virtual DeliveryTestsCallbacksHandler {
    ObservablePersistFullSegmentCallbackHandler(IPersistFullSegmentObserver* observer = NULL) :
        m_PersistFullSegmentObserver(observer) {
    }
   virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                               const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo,
                                                               ABR_DOWNLOAD_PROGRESS *downloadProgress) {
        if (NULL != m_PersistFullSegmentObserver.get()) {
            m_PersistFullSegmentObserver->persistFullSegment(data, dataLength, chunkInfo,segmentInfo,downloadProgress);
        }
        return DeliveryTestsCallbacksHandler::persistFullSegment(data, dataLength, chunkInfo,segmentInfo,downloadProgress);
    }
    porting::auto_ptr<IPersistFullSegmentObserver> m_PersistFullSegmentObserver;
};




class DownloadDelivererPreprocesor: public abr::mocks::TrivialPreprocessor, public deliverer::paced::DownloadDelivererRole<DownloadDelivererPreprocesor> {
public:

    /// A typedef for the Rol
    typedef deliverer::paced::DownloadDelivererRole<DownloadDelivererPreprocesor> DownloadImpl;
#ifdef _MSC_VER
    //With MS compiler extensions disabled, the simple friend definition doesn't work
    template<typename DownloadDelivererPreprocesor> friend  class deliverer::paced::DownloadDelivererRole;
#else
    friend class deliverer::paced::DownloadDelivererRole<DownloadDelivererPreprocesor>;
#endif

    DownloadDelivererPreprocesor(abr::DelivererCallback &callback, abr::StreamStatistics &statistics,abr::DeliveryMode &deliveryMode);
    virtual void acceptChunk(abr::porting::shared_ptr<abr::Chunk> chunk) ;


    virtual void release() {
        TrivialPreprocessor::release();
         m_previousChunk.reset();
         m_previousAudioChunk.reset();
         m_previousSubtitleChunk.reset();
    }

    void setSegmenter(porting::shared_ptr<abr::deliverer::paced::UnsegmentedChunkSegmenter> segmenter) {
        m_segmenter = segmenter;
    }

protected:
    void doDeliverStreamingReady(const deliverer::paced::UnsegmentedChunk::LIST &s, const deliverer::paced::UnsegmentedChunk::LIST::iterator &i,
                                 const bool followingFlush, const bool followingEcmPsiChange) ;
    bool doIsReadyToDeliverSegment(const deliverer::paced::UnsegmentedChunk::LIST::iterator &s) ;

    void doReceiveOneChunk(porting::shared_ptr<Chunk> &chunk) ;

    deliverer::paced::UnsegmentedChunk::LIST& getSegmentsList() ;

    /// The download progress structure
    porting::auto_ptr<m3u8::DownloadProgress> m_downloadProgress;

    /// A flag to indicate if we have delivered streaming ready or not.
    /// We can't rely on the delivery point acquirer any more.
    Primitive<bool,false> m_streamingReadyRaised;

    /// A boolean to record that the previous segment from persistFullSegment call was divided into parts.
    Primitive<bool,false> m_previousSegmentWasSplit;

    /// Segment index from the previous persistFullSegment call.
    Primitive<unsigned int,0> m_previousSegmentIndex;

    porting::shared_ptr<abr::deliverer::paced::UnsegmentedChunkSegmenter> m_segmenter;
    porting::shared_ptr<Chunk> m_previousChunk;
    porting::shared_ptr<Chunk> m_previousAudioChunk;
    porting::shared_ptr<Chunk> m_previousSubtitleChunk;
    deliverer::paced::UnsegmentedChunk::LIST m_list;

};


class DownloadDelivererTest : public BufferReceiverBasicFixture<DownloadDelivererPreprocesor, abr::mocks::DownloadFromExpectations> {
public:

    struct ObservableCallbacks : public ObservablePersistFullManifestCallbackHandler,
                                 public ObservablePersistFullSegmentCallbackHandler {


    };

    /**
     * Modified BufferReceiver object to prevent unnecessarily long test execution.
     */
    struct NotifyShutDownDone {
        virtual void operator()() = 0;
    };

    class DownloadReceiverNoWait : public abr::DownloadReceiver {
    public:
        DownloadReceiverNoWait(
            ABR_SESSION session,
            BaseSystemCounter &systemCounter,
            ReceiverCallback &callback,
            BaseBandwidthPolicy &bandwidthPolicy,
            ContentDownloader &contentDownloader,
            BaseChunkPreprocessor &chunkPreprocessor,
            BaseDeliveryQueue &deliveryQueue,
            StreamStatistics &streamStatistics,
            deliverer::DeliveryClock &deliveryClock,
            const StreamReferencePoint &streamReferencePoint,
            DeliveryMode &deliveryMode,
            SyncContextFactory &flushContextFactory,
            SyncContextFactory &abandonContextFactory,
            const abr_session_config_t &sessionConfig,
            InterruptibleSleepBase& sleeper,
            bool supportMultipleStreamDownloads,
            ChunkSegmenterProvider &segmenterProvider,
            abr::porting::auto_ptr<NotifyShutDownDone> notifyShutDownDone) :
            DownloadReceiver(session, systemCounter, callback, bandwidthPolicy, contentDownloader, chunkPreprocessor,
            deliveryQueue, streamStatistics, deliveryClock, streamReferencePoint, deliveryMode, flushContextFactory,
            abandonContextFactory, sessionConfig, sleeper, supportMultipleStreamDownloads, segmenterProvider),
            m_notifyShutDownDone(notifyShutDownDone){
        }

        /**
         * @see BufferReceiver::waitUntilSegmentAvailable().
         * As these tests are single-threaded, the wait on condition variable can be suppressed.
         */
        virtual bool waitUntilSegmentAvailable(const DurationMs timeout, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const unsigned long estimatedSegmentSize, bool requiresAvailableSegment, porting::mutex::scoped_lock *const relayLock) const {
            return true;
        }
        virtual void waitForShutDown() {
            (*m_notifyShutDownDone)();
            join();
        }
        abr::porting::auto_ptr<NotifyShutDownDone> m_notifyShutDownDone;
    };
    /**
     * @brief getBufferReceiver allows derived fixture to replace the BufferReceiver.
     * @return the  bufferReceiver to be used by the fixture
     */
    virtual abr::porting::auto_ptr<abr::BufferReceiver> getBufferReceiver() {
        struct notifyShutDownDoneImpl : public NotifyShutDownDone {
             notifyShutDownDoneImpl(abr::mocks::DownloadFromExpectations& testDownloaderType) :
                 m_testDownloaderType(testDownloaderType) {}
             virtual void operator()() {
                m_testDownloaderType.shutdownCalled();
            }
            abr::mocks::DownloadFromExpectations& m_testDownloaderType;
        };
        m_DownloadSegmenter.reset(new abr::deliverer::paced::UnsegmentedChunkSegmenter(iso13818_1::PCR().fromMilliseconds(m_sessionConfig._delayStartMs)));
        m_chunkPreprocessor->setSegmenter(m_DownloadSegmenter);
        return abr::porting::auto_ptr<abr::BufferReceiver>(new DownloadReceiverNoWait(
            0,
            replaceStubSystemCounter(),
            replaceStubCallbacks(),
            *m_bandwidthPolicy,
            *m_contentDownloader,
            *m_chunkPreprocessor,
            m_deliveryQueue,
            m_streamStatistics,
            *m_deliveryClock,
            m_streamReferencePoint,
            m_deliveryMode,
            m_flushContextFactory,
            m_abandonContextFactory,
            m_sessionConfig,
            m_sleeper,
            m_supportMultipleStreams,
            *this,
            abr::porting::auto_ptr<NotifyShutDownDone>(new notifyShutDownDoneImpl(*m_testDownloaderType))));
    }

    /**
     *  @see BufferReceiverBasicFixture::getBufferReceiver
     */
    abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }

    /**
     *  @see BufferReceiverBasicFixture::getBufferReceiver
     */
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_thisHandler;
    }

    ~DownloadDelivererTest () {
        m_chunkPreprocessor->release();
    }

    virtual ChunkSegmenter &getSplitter() {
        return *m_DownloadSegmenter;
    }

protected:
    /**
     * @brief m_thisHandler the callback stub to be used.
     */
    ObservableCallbacks m_thisHandler;

    porting::shared_ptr<abr::deliverer::paced::UnsegmentedChunkSegmenter> m_DownloadSegmenter;

};

#endif


}// network_tests

}// abr


#endif // DOWNLOADDELIVERERTEST_H
