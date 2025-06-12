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
#ifndef DOWNLOADRECEIVERTEST_H
#define DOWNLOADRECEIVERTEST_H

#include "BufferReceiverTest.h"
#include "DownloadReceiver.h"
#include "DownloadDelivererRole.h"
#include "UnsegmentedChunk.h"

namespace abr {

namespace network_tests {



struct CheckUrlProximityCallbacksHandler : virtual public abr::test::BufferReceiverCallbackHandler{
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
    virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
        return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK;
    }
};



class DownloadReceiverTest : public BufferReceiverNetworkInteractionTest {
public:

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
     * @brief replaceStubSystemCounter
     * @return
     */
    abr::BaseSystemCounter &replaceStubSystemCounter() {
        return *m_testDownloaderType;
    }

    /**
     * @brief replaceStubCallbacks
     * @return
     */
    abr::test::BufferReceiverCallbackHandler &replaceStubCallbacks() {
        return m_thisHandler;
    }

protected:
    /**
     * @brief m_thisHandler
     */
    CheckUrlProximityCallbacksHandler m_thisHandler;

};


}

}

#endif // DOWNLOADRECEIVERTEST_H
